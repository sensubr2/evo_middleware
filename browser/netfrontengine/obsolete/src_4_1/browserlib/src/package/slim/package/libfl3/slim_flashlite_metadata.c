/*
	slim_flashlite_metadata.c
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* flashlite metadata */

#include <slim/package/fl3/flmetadata.h>
#include <slim/package/fl3/flmswfel.h>
#include <slim/package/fl3/flmnsuri.h>
#include <slim/package/fl3/flmrdfel.h>
#include <slim/package/fl3/flmdcel.h>
#include <slim/package/fl3/flmxlinkat.h>
#include <slim/package/fl3/flmxmpdmel.h>
#include <slim/package/fl3/flmxmpmmel.h>
#include <slim/package/fl3/flmallel.h>

/* TFLMetaTree */

#define TFLMetaTree_NewItem(self, size) (TTree_NewItem(&(self)->fTree, (size)))
#define TFLMetaTree_LocateItem(self, pix) (TTree_LocateItem(&(self)->fTree, (pix)))
#define TFLMetaTree_UnlocateItem(self, pix) (TTree_UnlocateItem(&(self)->fTree, (pix)))
#define TFLMetaTree_ChainChildLast(self, parent, pix) (TTree_ChainChildLast(&(self)->fTree, (parent), (pix)))
#define TFLMetaTree_ParentItem(self, pix) (TTree_Parent(&(self)->fTree, (pix)))
#define TFLMetaTree_FirstChild(self, pix) (TTree_FirstChild(&(self)->fTree, (pix)))
#define TFLMetaTree_NextItem(self, pix) (TTree_Next(&(self)->fTree, (pix)))
#define TFLMetaTree_InitializeX(self) (TTree_Initialize(&(self)->fTree))
#define TFLMetaTree_FinalizeX(self) (TTree_Finalize(&(self)->fTree))
#define TFLMetaTree_RemoveItem(self,pix) (TTree_Remove(&(self)->fTree,(pix)))

struct TFLMElementInfo_ {
	TToken fBase;
};
typedef struct TFLMElementInfo_ TFLMElementInfo;

enum {
	SLIM_FLMETA_TYPEID_ROOT,
	SLIM_FLMETA_TYPEID_ELEMENT,
	SLIM_FLMETA_TYPEID_TEXT,
	SLIM_FLMETA_TYPEIDS
};

struct TFLMetaItemType_ {
	slim_int fID;
	slim_int fFlag;
};
typedef struct TFLMetaItemType_ TFLMetaItemType;

struct TFLMetaItem_Common_ {
	TFLMetaItemType *fType;
};
typedef struct TFLMetaItem_Common_ TFLMetaItem_Common;

struct TFLMetaItem_Root_ {
	TFLMetaItemType *fType;
};
typedef struct TFLMetaItem_Root_ TFLMetaItem_Root;

struct TFLMetaItem_Element_ {
	TFLMetaItemType *fType;
	TToken *fToken;
};
typedef struct TFLMetaItem_Element_ TFLMetaItem_Element;

struct TFLMetaItem_Text_ {
	TFLMetaItemType *fType;
	TString fString;
};
typedef struct TFLMetaItem_Text_ TFLMetaItem_Text;

union TFLMetaItem_ {
	TFLMetaItem_Common uCommon;
	TFLMetaItem_Root uRoot;
	TFLMetaItem_Element uElement;
	TFLMetaItem_Text uText;
};
typedef union TFLMetaItem_ TFLMetaItem;

SLIM_PRIVATE SLIM_ROM TFLMetaItemType gSlim_FLMetaItemType_Root = {
	SLIM_FLMETA_TYPEID_ROOT,
	SLIM_FLAG_NONE,
};
SLIM_PRIVATE SLIM_ROM TFLMetaItemType gSlim_FLMetaItemType_Element = {
	SLIM_FLMETA_TYPEID_ELEMENT,
	SLIM_FLAG_NONE,
};
SLIM_PRIVATE SLIM_ROM TFLMetaItemType gSlim_FLMetaItemType_Text = {
	SLIM_FLMETA_TYPEID_TEXT,
	SLIM_FLAG_NONE,
};

static slim_pix TFLMetaTree_NewRoot(TFLMetaTree *self);

static slim_bool
TFLMetaTree_Initialize(TFLMetaTree *self)
{
	if (!TFLMetaTree_InitializeX(self)) {
		return slim_false;
	}
	self->fRootPix = TFLMetaTree_NewRoot(self);
	if (!self->fRootPix) {
		TFLMetaTree_FinalizeX(self);
		return slim_false;
	}
	return slim_true;
}

static slim_pix
TFLMetaTree_NewRoot(TFLMetaTree *self)
{
	slim_pix pix;
	TFLMetaItem_Root *item;

	pix = TFLMetaTree_NewItem(self, sizeof(TFLMetaItem_Root));
	if (!pix) {
		return slim_pix_nil;
	}
	item = TFLMetaTree_LocateItem(self, pix);
	item->fType = (TFLMetaItemType*)&gSlim_FLMetaItemType_Root;
	TFLMetaTree_UnlocateItem(self, pix);
	return pix;
}

static TToken *
TFLMetaTree_GetElementInfo(TFLMetaTree *self, slim_pix in_pix)
{
	TFLMetaItem *item;
	TToken *token;

	item = TFLMetaTree_LocateItem(self, in_pix);
	if (item->uCommon.fType->fID != SLIM_FLMETA_TYPEID_ELEMENT) {
		TFLMetaTree_UnlocateItem(self, in_pix);
		return slim_nil;
	}
	token = item->uElement.fToken;
	TFLMetaTree_UnlocateItem(self, in_pix);
	return token;
}

static slim_pix
TFLMetaTree_NewElement(TFLMetaTree *self, TFLMElementInfo *in_elem_info)
{
	slim_pix pix;
	TFLMetaItem_Element *item;

	pix = TFLMetaTree_NewItem(self, sizeof(TFLMetaItem_Element));
	if (!pix) {
		return slim_pix_nil;
	}
	item = TFLMetaTree_LocateItem(self, pix);
	item->fType = (TFLMetaItemType*)&gSlim_FLMetaItemType_Element;
	item->fToken = &in_elem_info->fBase;
	TFLMetaTree_UnlocateItem(self, pix);
	return pix;
}

static slim_pix
TFLMetaTree_NewText(TFLMetaTree *self, slim_char *in_str, slim_int in_len)
{
	TString str;
	slim_pix pix;
	TFLMetaItem_Text *item;

	str = String_NewSS(in_str, in_len);
	if (!str) {
		return slim_pix_nil;
	}
	pix = TFLMetaTree_NewItem(self, sizeof(TFLMetaItem_Text));
	if (!pix) {
		TString_Delete(str);
		return slim_pix_nil;
	}
	item = TFLMetaTree_LocateItem(self, pix);
	item->fType = (TFLMetaItemType*)&gSlim_FLMetaItemType_Text;
	item->fString = str;
	TFLMetaTree_UnlocateItem(self, pix);
	return pix;
}

static slim_pix
TFLMetaTree_FindChild(TFLMetaTree *self, slim_pix in_parent_pix, slim_int in_id)
{
	slim_pix pix;
	TToken *token;

	pix = TFLMetaTree_FirstChild(self, in_parent_pix);
	while (pix) {
		token = TFLMetaTree_GetElementInfo(self, pix);
		if (token && token->fID == in_id) {
			return pix;
		}
		pix = TFLMetaTree_NextItem(self, pix);
	}
	return slim_pix_nil;
}

static void
TFLMetaTree_TidyItem(TFLMetaTree *self, slim_pix in_pix)
{
	TTreeTraverse trav;
	TFLMetaItem *item;
	slim_pix pix;
	slim_int dir;

	TTreeTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	for (;;) {
		if (TTreeTraverse_Visited(&trav, in_pix, SLIM_UP)) {
			break;
		}
		TTreeTraverse_Next(&trav, &self->fTree, &pix, &dir);
		if (dir == SLIM_DOWN){
			item = TFLMetaTree_LocateItem(self, pix);
			if (item->uCommon.fType->fID == SLIM_FLMETA_TYPEID_TEXT)
				TString_Delete(item->uText.fString);
			TFLMetaTree_UnlocateItem(self, pix);
		}
	}
	return;
}

static void
TFLMetaTree_DeleteItem(TFLMetaTree *self, slim_pix in_pix)
{
	TFLMetaTree_TidyItem(self, in_pix);
	TFLMetaTree_RemoveItem(self, in_pix);
	return;
}

static void
TFLMetaTree_Finalize(TFLMetaTree *self)
{
	TFLMetaTree_TidyItem(self, self->fRootPix);
	TFLMetaTree_FinalizeX(self);
	slim_memset(self, 0, sizeof(TFLMetaTree));
	return;
}

/* TFLMetaParser */
#define SLIM_FOMAFLMeta_FOUND_ROOT_ELEMENT 0x00000001

struct TFLMetaParserClass_ {
	TXMLTokenizerClass fXMLTokenizerClass;
	TTextXMLReaderClass fTextXMLReaderClass;
	TXMLContentHandlerClass fContentHandlerClass;
	TXMLErrorHandlerClass fErrorHandlerClass;
	TXMLLexicalHandlerClass fLexicalHandlerClass;
};
typedef struct TFLMetaParserClass_ TFLMetaParserClass;

struct TFLMetaParser_ {
	TXMLContentHandler fContentHandler;
	TXMLErrorHandler fErrorHandler;
	TXMLLexicalHandler fLexicalHandler;
	TTextXMLReader fTextReader;
	slim_pix fWriterPix;
	TFLMetaTree *fTree;
	TString fUnknownTag;
	slim_int fFlag;
};
typedef struct TFLMetaParser_ TFLMetaParser;

static slim_pix
TFLMetaParser_OpenElement(TFLMetaParser *self, TFLMElementInfo *in_elem_info)
{
	slim_pix pix;

	pix = TFLMetaTree_NewElement(self->fTree, in_elem_info);
	if (!pix) {
		return slim_pix_nil;
	}
	TFLMetaTree_ChainChildLast(self->fTree, self->fWriterPix, pix);
	self->fWriterPix = pix;
	return pix;
}

static slim_bool
TFLMetaParser_CloseElement(TFLMetaParser *self, TFLMElementInfo *in_elem_info)
{
	TToken *token;
	TFLMetaTree *tree = self->fTree;
	
	token = TFLMetaTree_GetElementInfo(tree, self->fWriterPix);
	if (!token || token != &in_elem_info->fBase) {
		return slim_false;
	}

	self->fWriterPix = TFLMetaTree_ParentItem(tree, self->fWriterPix);
	return slim_true;
}

static slim_bool
TFLMetaParser_AppendText(TFLMetaParser *self, slim_char *in_str, slim_int in_len)
{
	slim_pix pix;
	pix = TFLMetaTree_NewText(self->fTree, in_str, in_len);
	if (!pix) {
		return slim_false;
	}
	TFLMetaTree_ChainChildLast(self->fTree, self->fWriterPix, pix);
	return slim_true;
}

static TFLMElementInfo*
FLMElementInfo_FindElementFromNS(slim_char *in_uri, slim_int in_uri_len, slim_char *in_elem, slim_int in_elem_len)
{
	TFLMNSURIInfo *ns_info;
	TFLMElementInfo *elem_info = slim_nil;

	ns_info = FLMNSURIInfo_CaseFindSS(in_uri, in_uri_len);
	if (ns_info) {
		if (ns_info->fBase.fID == SLIM_FLMSCHEMA_RDF) {
			elem_info = (TFLMElementInfo*)FLMRDFElementInfo_CaseFindSS(in_elem, in_elem_len);
		} else if (ns_info->fBase.fID == SLIM_FLMSCHEMA_DUBLIN_CORE) {
			elem_info = (TFLMElementInfo*)FLMDCElementInfo_CaseFindSS(in_elem, in_elem_len);;
		} else if (ns_info->fBase.fID == SLIM_FLMSCHEMA_SWF) {
			elem_info = (TFLMElementInfo*)FLMSWFElementInfo_CaseFindSS(in_elem, in_elem_len);
		} else if (ns_info->fBase.fID == SLIM_FLMSCHEMA_XMPMM) {
			elem_info = (TFLMElementInfo*)FLMXMPMMElementInfo_CaseFindSS(in_elem, in_elem_len);
		} else if (ns_info->fBase.fID == SLIM_FLMSCHEMA_XMPDM) {
			elem_info = (TFLMElementInfo*)FLMXMPDMElementInfo_CaseFindSS(in_elem, in_elem_len);
		} else if (ns_info->fBase.fID == SLIM_FLMSCHEMA_XLINK) {
			elem_info = (TFLMElementInfo*)FLMXLINKAttributeInfo_CaseFindSS(in_elem, in_elem_len);
		} else {
			return slim_nil;
		}
		if (elem_info) {
			return (TFLMElementInfo*)FLMALLElementInfo_CaseFindSS(in_elem, in_elem_len);
		}
	}
	return slim_nil;
}

/* SAX Event Handler */
static slim_int
FLMetaParser_HandleStartElement(TXMLContentHandler *self, slim_split_ss *in_uri, 
	slim_split_ss *in_localname, slim_split_ss *in_qname, TXMLAttributes *in_attributes)
{
	slim_pix pix;
	TFLMetaParser *parser = (TFLMetaParser *)TXMLContentHandler_GetUserData(self);
	TFLMElementInfo *elem_info = slim_nil;

	if (parser->fUnknownTag) {
		SLIM_DP(("skip open tag: %.*s", in_localname->len, in_localname->s));
		return SLIM_SAXHNDL_E_OK;
	}

	if (in_uri) {
		elem_info = FLMElementInfo_FindElementFromNS(in_uri->s, in_uri->len, in_localname->s, in_localname->len);
	}

	if (!elem_info) {
		SLIM_DP(("unknown open tag: %.*s", in_localname->len, in_localname->s));
		parser->fUnknownTag = String_NewSS(in_localname->s, in_localname->len);
		return SLIM_SAXHNDL_E_OK;
	}

	pix = TFLMetaParser_OpenElement(parser, elem_info);
	if (!pix) {
		return SLIM_SAXHNDL_E_NOMEM;
	}
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
FLMetaParser_HandleEndElement(TXMLContentHandler *self, slim_split_ss *in_uri, 
	slim_split_ss *in_localname, slim_split_ss *in_qname)
{
	TFLMetaParser *parser = (TFLMetaParser *)TXMLContentHandler_GetUserData(self);
	TFLMElementInfo *elem_info = slim_nil;

	if (parser->fUnknownTag) {
		if (TString_IEqualSS(parser->fUnknownTag, in_localname->s, in_localname->len)) {
			TString_Delete(parser->fUnknownTag);
			parser->fUnknownTag = slim_nil;
		} else {
			SLIM_DP(("skip close tag: %.*s", in_localname->len, in_localname->s));
		}
		return SLIM_SAXHNDL_E_OK;
	}
	
	if (in_uri) {
		elem_info = FLMElementInfo_FindElementFromNS(in_uri->s, in_uri->len, in_localname->s, in_localname->len);
	}
	
	if (!elem_info) {
		SLIM_DP(("unknown close tag: %.*s", in_localname->len, in_localname->s));
		return SLIM_SAXHNDL_E_PARSE;
	}
	if (!TFLMetaParser_CloseElement(parser, elem_info)) {
		return SLIM_SAXHNDL_E_PARSE;
	}

	return SLIM_SAXHNDL_E_OK;
}

static slim_int
FLMetaParser_HandleCharacters(TXMLContentHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	TFLMetaParser *parser = (TFLMetaParser *)TXMLContentHandler_GetUserData(self);

	if (parser->fUnknownTag) {
		SLIM_DP(("skip chracters: %.*s", in_len, in_str));
		return SLIM_SAXHNDL_E_OK;
	}
	if (!TFLMetaParser_AppendText(parser, in_str, in_len)) {
		return SLIM_SAXHNDL_E_NOMEM;
	}

	return SLIM_SAXHNDL_E_OK;
}

static slim_int
FLMetaParser_HandleIgnorableWhitespace(TXMLContentHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	TFLMetaParser *parser = (TFLMetaParser *)TXMLContentHandler_GetUserData(self);
	slim_pix root_pix;
	
	if (!(parser->fFlag & SLIM_FOMAFLMeta_FOUND_ROOT_ELEMENT)) {
		root_pix = TFLMetaTree_FirstChild(parser->fTree, parser->fTree->fRootPix);
		if (!root_pix) {
			return SLIM_SAXHNDL_E_OK;
		} else {
			parser->fFlag |= SLIM_FOMAFLMeta_FOUND_ROOT_ELEMENT;
		}
	}

	if (!TFLMetaParser_AppendText(parser, in_str+in_off, in_len)) {
		return SLIM_SAXHNDL_E_NOMEM;
	}
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
FLMetaParser_HandleStartDTD(TXMLLexicalHandler *self, slim_split_ss *in_name, slim_split_ss *in_pubid, slim_split_ss *in_sysid)
{
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
FLMetaParser_HandleWarning(TXMLErrorHandler *self, TSAXParseException *in_e)
{
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
FLMetaParser_HandleFatalError(TXMLErrorHandler *self, TSAXParseException *in_e)
{
	return SLIM_SAXHNDL_E_PARSE;
}

static slim_int
FLMetaParser_HandleError(TXMLErrorHandler *self, TSAXParseException *in_e)
{
	return SLIM_SAXHNDL_E_PARSE;
}

static void
FLMetaParser_Initialize(TFLMetaParserClass *self)
{
	XMLTokenizer_Initialize(&self->fXMLTokenizerClass);
	TextXMLReader_Initialize(&self->fTextXMLReaderClass, &self->fXMLTokenizerClass);

	XMLContentHandler_Initialize(&self->fContentHandlerClass);
	self->fContentHandlerClass.fStartElement = FLMetaParser_HandleStartElement;
	self->fContentHandlerClass.fEndElement = FLMetaParser_HandleEndElement;
	self->fContentHandlerClass.fCharacters = FLMetaParser_HandleCharacters;
	self->fContentHandlerClass.fIgnorableWhitespace = FLMetaParser_HandleIgnorableWhitespace;

	XMLErrorHandler_Initialize(&self->fErrorHandlerClass);
	self->fErrorHandlerClass.fWarning = FLMetaParser_HandleWarning;
	self->fErrorHandlerClass.fError = FLMetaParser_HandleError;
	self->fErrorHandlerClass.fFatalError = FLMetaParser_HandleFatalError;

	XMLLexicalHandler_Initialize(&self->fLexicalHandlerClass);
	self->fLexicalHandlerClass.fStartDTD = FLMetaParser_HandleStartDTD;
}

static void
FLMetaParser_Finalize(TFLMetaParserClass *self)
{
	XMLContentHandler_Finalize(&self->fContentHandlerClass);
	XMLErrorHandler_Finalize(&self->fErrorHandlerClass);
	XMLLexicalHandler_Finalize(&self->fLexicalHandlerClass);
	TextXMLReader_Finalize(&self->fTextXMLReaderClass);
	XMLTokenizer_Finalize(&self->fXMLTokenizerClass);
}

static slim_bool
TFLMetaParser_Initialize(TFLMetaParser *self, TFLMetaParserClass *in_class, TFLMetaTree *in_tree)
{
	slim_memset(self, 0, sizeof(TFLMetaParser));

	TXMLContentHandler_Init(&self->fContentHandler, &in_class->fContentHandlerClass, (slim_opaque)self);
	TXMLErrorHandler_Init(&self->fErrorHandler, &in_class->fErrorHandlerClass, (slim_opaque)self);
	TXMLLexicalHandler_Init(&self->fLexicalHandler, &in_class->fLexicalHandlerClass, (slim_opaque)self);
	if (!TTextXMLReader_Init(&self->fTextReader, &in_class->fTextXMLReaderClass, (slim_opaque)self)) {
		TXMLContentHandler_Tidy(&self->fContentHandler);
		TXMLErrorHandler_Tidy(&self->fErrorHandler);
		return slim_false;
	}
	TXMLReader_SetContentHandler(&self->fTextReader.fBase, &self->fContentHandler);
	TXMLReader_SetErrorHandler(&self->fTextReader.fBase, &self->fErrorHandler);
	TXMLReader_SetProperty(&self->fTextReader.fBase, SLIM_T("http://xml.org/sax/properties/lexical-handler"), 45, (slim_opaque)&self->fLexicalHandler);

	self->fTree = in_tree;
	self->fWriterPix = in_tree->fRootPix;
	self->fUnknownTag = slim_nil;
	self->fFlag = 0;
	SLIM_ASSERT(in_tree->fRootPix != slim_pix_nil);
	return slim_true;
}

static void
TFLMetaParser_Finalize(TFLMetaParser *self)
{
	TXMLReader_Tidy(&self->fTextReader.fBase);
	TXMLContentHandler_Tidy(&self->fContentHandler);
	TXMLErrorHandler_Tidy(&self->fErrorHandler);
	if (self->fUnknownTag) {
		TString_Delete(self->fUnknownTag);
	}
	return;
}

static slim_int
TFLMetaTree_Parse(TFLMetaTree *self, slim_char *in_s, slim_int in_len)
{
	TFLMetaParserClass classe;
	TFLMetaParser parser;
	TXMLReaderInput input;
	slim_int charset, err;

	charset = SLIM_CHARSET_UTF_8;

	FLMetaParser_Initialize(&classe);
	if (!TFLMetaParser_Initialize(&parser, &classe, self)) {
		FLMetaParser_Finalize(&classe);
		return SLIM_E_NOMEM;
	}

	TXMLReaderInput_Initialize(&input, in_s, in_len, charset, slim_true);
	do {
		err = TXMLReader_Parse(&parser.fTextReader.fBase, &input, SLIM_INT_MAX);
	} while (err == SLIM_READER_E_WOULDBLOCK);

	TXMLReaderInput_Finalize(&input);
	TFLMetaParser_Finalize(&parser);
	FLMetaParser_Finalize(&classe);
	switch (err) {
	case SLIM_READER_E_OK:
		/* fall through */
	case SLIM_READER_E_EOF:
		return SLIM_E_OK;
	case SLIM_READER_E_NOMEM:
		return SLIM_E_NOMEM;
	case SLIM_READER_E_GENERIC:
		/* fall through */
	default:
		return SLIM_E_GENERIC;
	}
}

static slim_pix
TFLMetaTree_RootElementPix(TFLMetaTree *self)
{
	slim_pix root_pix;
	TToken *token;

	root_pix = TFLMetaTree_FirstChild(self, self->fRootPix);
	if (!root_pix) {
		return slim_pix_nil;
	}
	token = TFLMetaTree_GetElementInfo(self, root_pix);

	if (!token || token->fID != SLIM_TKID_FLMALLEL_RDF) {
		return slim_pix_nil;
	}
	return root_pix;
}

/* Internal API */

slim_int
TFLMetadataParams_InitializeX(TFLMetadataParams *self)
{
	TFLMetaTree *tree;

	slim_memset(self, 0, sizeof(TFLMetadataParams));

	tree = &self->fFLMetaTree;
	if (!TFLMetaTree_Initialize(tree)) {
		return SLIM_E_GENERIC;
	}
	return SLIM_E_OK;
}

void
TFLMetadataParams_FinalizeX(TFLMetadataParams *self)
{
	if (self->fFLMetaTree.fRootPix) {
		TFLMetaTree_Finalize(&self->fFLMetaTree);
	}
	return;
}

slim_int
TFLMetadataParams_CountMetaParamsX(TFLMetadataParams *self, slim_int in_id)
{
	TToken *token;
	slim_pix root_pix, pix;
	slim_int cnt = 0;

	root_pix = TFLMetaTree_RootElementPix(&self->fFLMetaTree);
	if (!root_pix) {
		return SLIM_E_GENERIC;
	}

	pix = TFLMetaTree_FindChild(&self->fFLMetaTree, root_pix, SLIM_TKID_FLMRDFEL_Description);
	if (!pix) {
		return SLIM_E_GENERIC;
	}
	pix = TFLMetaTree_FirstChild(&self->fFLMetaTree, pix);
	while (pix) {
		token = TFLMetaTree_GetElementInfo(&self->fFLMetaTree, pix);
		if (token) {
			if (token->fID == in_id) {
				cnt++;
			}
		}
		pix = TFLMetaTree_NextItem(&self->fFLMetaTree, pix);
	}
	return cnt;
}

TString
TFLMetadataParams_GetMetaParamsX(TFLMetadataParams *self, slim_int in_id, slim_int in_num)
{
	TFLMetaItem *item;
	TToken *token;
	slim_pix root_pix, pix, txt_pix;
	TString str, result;
	TStringFormatCookie cookie;
	slim_int cnt = 0;

	if (in_num<0) {
		return slim_nil;
	}

	root_pix = TFLMetaTree_RootElementPix(&self->fFLMetaTree);
	if (!root_pix) {
		return slim_nil;
	}

	pix = TFLMetaTree_FindChild(&self->fFLMetaTree, root_pix, SLIM_TKID_FLMRDFEL_Description);
	if (!pix) {
		return slim_nil;
	}
	pix = TFLMetaTree_FirstChild(&self->fFLMetaTree, pix);
	while (pix) {
		token = TFLMetaTree_GetElementInfo(&self->fFLMetaTree, pix);
		if (token) {
			if (token->fID == in_id) {
				if (cnt == in_num) {
					result = String_NewSS(slim_nil, 0);
					if (!result) {
						return slim_nil;
					}
					TString_StartFormat(result, &cookie);
					txt_pix = TFLMetaTree_FirstChild(&self->fFLMetaTree, pix);
					while (txt_pix) {
						item = TFLMetaTree_LocateItem(&self->fFLMetaTree, txt_pix);
						if (item->uCommon.fType->fID == SLIM_FLMETA_TYPEID_TEXT) {
							str = item->uText.fString;
							TFLMetaTree_UnlocateItem(&self->fFLMetaTree, txt_pix);
							if (!TString_FormatTS(result, &cookie, str)) {
								TString_EndFormat(result, &cookie);
								TString_Delete(result);
								return slim_nil;
							}
						} else {
							TFLMetaTree_UnlocateItem(&self->fFLMetaTree, txt_pix);
						}
						txt_pix = TFLMetaTree_NextItem(&self->fFLMetaTree, txt_pix);
					}
					TString_EndFormat(result, &cookie);
					return result;
				}
				cnt++;
			}
		}
		pix = TFLMetaTree_NextItem(&self->fFLMetaTree, pix);
	}
	return slim_nil;
}

slim_int
TFLMetadataParams_LoadX(TFLMetadataParams *self, slim_byte *in_data, slim_int in_data_len)
{
	slim_int err;
	slim_pix pix;

	/* delete current data */
	pix = TFLMetaTree_RootElementPix(&self->fFLMetaTree);
	if (pix) {
		TFLMetaTree_DeleteItem(&self->fFLMetaTree, pix);
	}

	err = TFLMetaTree_Parse(&self->fFLMetaTree, (slim_char*)in_data, in_data_len);
	if (SLIM_E_OK != err) {
		return err;
	}
	return err;	
}

