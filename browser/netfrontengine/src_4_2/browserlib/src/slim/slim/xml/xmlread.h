/*
	xmlread.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#ifndef SLIM_XML_READER_H
#define SLIM_XML_READER_H

#include <slim/libinet.h>

SLIM_BEGIN_C_LINKAGE

/* declare */
typedef struct TXMLAttrItem_ TXMLAttrItem;
typedef struct TXMLReader_ TXMLReader;

/*
 * XMLAttributes
 */
typedef struct TXMLAttributes_ TXMLAttributes;
struct TXMLAttributes_ {
	TSpecFastArray fAttrList;
	TString fWholeString;
	slim_int fWholeStringLen;
	slim_char *fLockedString;
};

enum {
	SLIM_XMLATTR_GET_QNAME,
	SLIM_XMLATTR_GET_LOCALNAME,
	SLIM_XMLATTR_GET_VALUE
};

/* API */
#define TXMLAttributes_GetIndex(self, uri, lname) TXMLAttributes_GetIndexByX((self),(uri),(lname),slim_false)
#define TXMLAttributes_GetIndexByQName(self,qname) TXMLAttributes_GetIndexByX((self),slim_nil,(qname),slim_true)
#define TXMLAttributes_GetQName(self, i, s, l) TXMLAttributes_GetX((self), (i), (s), (l), SLIM_XMLATTR_GET_QNAME)
#define TXMLAttributes_GetLocalName(self, i, s, l) TXMLAttributes_GetX((self), (i), (s), (l), SLIM_XMLATTR_GET_LOCALNAME)
#define TXMLAttributes_GetValue(self, i, s, l) TXMLAttributes_GetX((self), (i), (s), (l), SLIM_XMLATTR_GET_VALUE)
#define TXMLAttributes_LockQName(self, i, s, l) TXMLAttributes_LockUnlockX((self), (i), (s), (l), SLIM_XMLATTR_GET_QNAME, slim_true)
#define TXMLAttributes_UnlockQName(self, i, s, l) TXMLAttributes_LockUnlockX((self), (i), (s), (l), SLIM_XMLATTR_GET_QNAME, slim_false)
#define TXMLAttributes_LockLocalName(self, i, s, l) TXMLAttributes_LockUnlockX((self), (i), (s), (l), SLIM_XMLATTR_GET_LOCALNAME, slim_true)
#define TXMLAttributes_UnlockLocalName(self, i, s, l) TXMLAttributes_LockUnlockX((self), (i), (s), (l), SLIM_XMLATTR_GET_LOCALNAME, slim_false)
#define TXMLAttributes_LockValue(self, i, s, l) TXMLAttributes_LockUnlockX((self), (i), (s), (l), SLIM_XMLATTR_GET_VALUE, slim_true)
#define TXMLAttributes_UnlockValue(self, i, s, l) TXMLAttributes_LockUnlockX((self), (i), (s), (l), SLIM_XMLATTR_GET_VALUE, slim_false)

/*
 * XMLReaderInput
 */
typedef struct TXMLReaderInput_ TXMLReaderInput;
struct TXMLReaderInput_ {
	TReaderInput fBase;
	TFixedString fPublicID;
	TURLString fSystemID;
};

/* API */
#define TXMLReaderInput_GetPublicID(self) ((self)->fPublicID)
#define TXMLReaderInput_GetSystemID(self) ((self)->fSystemID)


/*
 * XMLLocator
 */

typedef struct TXMLLocator_ TXMLLocator;
struct TXMLLocator_ {
	slim_int fLine;
	slim_int fColumn;
	TFixedString fPublicID;
	TURLString fSystemID;
};

/* API */
#define TXMLLocator_GetLineNumber(self) ((self)->fLine)
#define TXMLLocator_GetColumnNumber(self) ((self)->fColumn)
#define TXMLLocator_GetPublicID(self) ((self)->fPublicID)
#define TXMLLocator_GetSystemID(self) ((self)->fSystemID)

/*
 * SAXParseException
 */
typedef struct TSAXParseException_ TSAXParseException;
struct TSAXParseException_ {
	TString fExceptionID;
	slim_int fExceptionType;
	TXMLLocator fLocator;
};

/* API */
#define TSAXParseException_GetExceptionID(self) ((self)->fExceptionID)
#define TSAXParseException_GetExceptionType(self) ((self)->fExceptionType)
#define TSAXParseException_GetLineNumber(self) (TXMLLocator_GetLineNumber(&(self)->fLocator))
#define TSAXParseException_GetColumnNumber(self) (TXMLLocator_GetColumnNumber(&(self)->fLocator))
#define TSAXParseException_GetPublicID(self) (TXMLLocator_GetPublicID(&(self)->fLocator))
#define TSAXParseException_GetSystemID(self) (TXMLLocator_GetSystemID(&(self)->fLocator))
#define TSAXParseException_GetLocator(self) (&(self)->fLocator)


/*
 * XMLContentHandler
 */
typedef struct TXMLContentHandler_ TXMLContentHandler;
typedef struct TXMLContentHandlerClass_ TXMLContentHandlerClass;

typedef void (*XMLContentHandler_TidyProc)(TXMLContentHandler *self);
struct TXMLContentHandlerClass_ {
	XMLContentHandler_TidyProc fTidy;
	slim_int (*fStartDocument)(TXMLContentHandler *self);
	slim_int (*fEndDocument)(TXMLContentHandler *self);
	slim_int (*fStartElement)(TXMLContentHandler *self, slim_split_ss *in_uri, slim_split_ss *in_localname, slim_split_ss *in_qname, TXMLAttributes *in_attributes);
	slim_int (*fEndElement)(TXMLContentHandler *self, slim_split_ss *in_uri, slim_split_ss *in_localname, slim_split_ss *in_qname);
	slim_int (*fCharacters)(TXMLContentHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len);
	slim_int (*fIgnorableWhitespace)(TXMLContentHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len);
	slim_int (*fProcessingInstruction)(TXMLContentHandler *self, slim_split_ss *in_target, slim_split_ss *in_data);
	slim_int (*fSkippedEntity)(TXMLContentHandler *self, slim_split_ss *in_name);
	slim_int (*fStartPrefixMapping)(TXMLContentHandler *self, slim_split_ss *in_prefix, slim_split_ss *in_uri, slim_bool in_is_strict_mode);
	slim_int (*fEndPrefixMapping)(TXMLContentHandler *self, slim_split_ss *in_prefix);
	void (*fSetDocumentLocator)(TXMLContentHandler *self, TXMLLocator *in_locator);
};

struct TXMLContentHandler_ {
	TXMLContentHandlerClass *fClass;
	slim_opaque fUserData;
};

/* API */
#define TXMLContentHandler_GetUserData(self) ((self)->fUserData)

/*
 * XMLDTDHandler
 */
typedef struct TXMLDTDHandler_ TXMLDTDHandler;
typedef struct TXMLDTDHandlerClass_ TXMLDTDHandlerClass;
typedef void (*XMLDTDHandler_TidyProc)(TXMLDTDHandler *self);
struct TXMLDTDHandlerClass_ {
	XMLDTDHandler_TidyProc fTidy;
	slim_int (*fNotationDecl)(TXMLDTDHandler *self, slim_split_ss *in_name, slim_split_ss *in_pub_id, slim_split_ss *in_sys_id);
	slim_int (*fUnparsedEntityDecl)(TXMLDTDHandler *self, slim_split_ss *in_name, slim_split_ss *in_pub_id, slim_split_ss *in_sys_id, slim_split_ss *in_notation);
};

struct TXMLDTDHandler_ {
	TXMLDTDHandlerClass *fClass;
	slim_opaque fUserData;
};

/* API */
#define TXMLDTDHandler_GetUserData(self) ((self)->fUserData)


/*
 * XMLErrorHandler
 */
typedef struct TXMLErrorHandler_ TXMLErrorHandler;
typedef struct TXMLErrorHandlerClass_ TXMLErrorHandlerClass;
typedef void (*XMLErrorHandler_TidyProc)(TXMLErrorHandler *self);
struct TXMLErrorHandlerClass_ {
	XMLErrorHandler_TidyProc fTidy;
	slim_int (*fWarning)(TXMLErrorHandler *self, TSAXParseException *in_e);
	slim_int (*fError)(TXMLErrorHandler *self, TSAXParseException *in_e);
	slim_int (*fFatalError)(TXMLErrorHandler *self, TSAXParseException *in_e);
};

struct TXMLErrorHandler_ {
	TXMLErrorHandlerClass *fClass;
	slim_opaque fUserData;
};

/* API */
#define TXMLErrorHandler_GetUserData(self) ((self)->fUserData)

/*
 * XMLLexicalHandler
 */
typedef struct TXMLLexicalHandler_ TXMLLexicalHandler;
typedef struct TXMLLexicalHandlerClass_ TXMLLexicalHandlerClass;
typedef void (*XMLLexicalHandler_TidyProc)(TXMLLexicalHandler *self);
struct TXMLLexicalHandlerClass_{
	XMLLexicalHandler_TidyProc fTidy;
	slim_int (*fComment)(TXMLLexicalHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len);
	slim_int (*fStartCDATA)(TXMLLexicalHandler *self);
	slim_int (*fEndCDATA)(TXMLLexicalHandler *self);
	slim_int (*fStartDTD)(TXMLLexicalHandler *self, slim_split_ss *in_name, slim_split_ss *in_pub_id, slim_split_ss *in_sys_id);
	slim_int (*fEndDTD)(TXMLLexicalHandler *self);
	slim_int (*fStartEntity)(TXMLLexicalHandler *self, slim_split_ss *in_name);
	slim_int (*fEndEntity)(TXMLLexicalHandler *self, slim_split_ss *in_name);
};

struct TXMLLexicalHandler_{
	TXMLLexicalHandlerClass *fClass;
	slim_opaque fUserData;
};

/* API */
#define TXMLLexicalHandler_GetUserData(self) ((self)->fUserData)

/*
 * TXMLDeclHandler
 */
typedef struct TXMLDeclHandler_ TXMLDeclHandler;
typedef struct TXMLDeclHandlerClass_ TXMLDeclHandlerClass;
typedef void (*XMLDeclHandler_TidyProc)(TXMLDeclHandler *self);
struct TXMLDeclHandlerClass_ {
	XMLDeclHandler_TidyProc fTidy;
	slim_int (*fAttributeDecl)(TXMLDeclHandler *self, slim_split_ss *in_elem_name, slim_split_ss *in_attr_name, slim_split_ss *in_type, slim_split_ss *in_mode, slim_split_ss *in_value);
	slim_int (*fElementDecl)(TXMLDeclHandler *self, slim_split_ss *in_name, slim_split_ss *in_model);
	slim_int (*fExternalEntityDecl)(TXMLDeclHandler *self, slim_split_ss *in_name, slim_split_ss *in_pub_id, slim_split_ss *in_sys_id);
	slim_int (*fInternalEntityDecl)(TXMLDeclHandler *self, slim_split_ss *in_name, slim_split_ss *in_value);
};

struct TXMLDeclHandler_ {
	TXMLDeclHandlerClass *fClass;
	slim_opaque fUserData;
};

/* API */
#define TXMLDeclHandler_GetUserData(self) ((self)->fUserData)

/*
 * SLIM original handler
 */
typedef struct TXMLReaderCallbacks_ TXMLReaderCallbacks;
typedef void (*XMLReaderCallbacks_NotifyEncodingProc)(TXMLReaderCallbacks *in_self, slim_int in_charset);
typedef slim_int (*XMLReaderCallBacks_HandleReferenceProc)(TXMLReaderCallbacks *in_self, slim_char *out_buf, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_case);
typedef slim_int (*XMLReaderCallBacks_HandleEntityProc)(TXMLReaderCallbacks *in_self, slim_int in_code);

struct TXMLReaderCallbacks_ {
	slim_opaque fUserData;
	XMLReaderCallbacks_NotifyEncodingProc fNotifyEncoding;
	XMLReaderCallBacks_HandleReferenceProc fHandleReferenceProc;
	XMLReaderCallBacks_HandleEntityProc fHandleEntityProc;
};

/*
 * XMLReader
 */

typedef struct TXMLReaderClass_ TXMLReaderClass;

typedef slim_int (*XMLReader_ParseOneProc)(TXMLReader *self, TXMLReaderInput *inout_input);
typedef void (*XMLReader_TidyProc)(TXMLReader *self);
typedef slim_int (*XMLReader_GetFeatureProc)(TXMLReader *self, slim_char *in_name, slim_int in_name_len, slim_bool *out_enabled);
typedef slim_int (*XMLReader_SetFeatureProc)(TXMLReader *self, slim_char *in_name, slim_int in_name_len, slim_bool in_enable);
typedef slim_int (*XMLReader_GetPropertyProc)(TXMLReader *self, slim_char *in_name, slim_int in_name_len, slim_opaque *out_data);
typedef slim_int (*XMLReader_SetProtertyProc)(TXMLReader *self,  slim_char *in_name, slim_int in_name_len, slim_opaque in_data);

struct TXMLReaderClass_ {
	XMLReader_ParseOneProc fParseOne;
	XMLReader_TidyProc fTidy;
	XMLReader_GetFeatureProc fGetFeature;
	XMLReader_SetFeatureProc fSetFeature;
	XMLReader_GetPropertyProc fGetProperty;
	XMLReader_SetProtertyProc fSetProperty;
	TCDATAFormatterClass fCDATAFormatterClass; /* default CDATAFormatter */
};


enum {
#define SLIM_SAXHNDL_E_OK	SLIM_TKHNDL_E_OK
#define SLIM_SAXHNDL_E_NOTFOUND	SLIM_TKHNDL_E_NOTFOUND
#define SLIM_SAXHNDL_E_WOULDBLOCK	SLIM_TKHNDL_E_WOULDBLOCK
#define SLIM_SAXHNDL_E_NOMEM	SLIM_TKHNDL_E_NOMEM
#define SLIM_SAXHNDL_E_GENERIC	SLIM_TKHNDL_E_GENERIC

	SLIM_SAXHNDL_E_START = SLIM_TKHNDL_EXCEPTIONS,
	SLIM_SAXHNDL_E_PARSE,
	SLIM_SAXHNDL_EXCEPTIONS
};

enum {
#define SLIM_XMLREADER_E_OK	SLIM_READER_E_OK
#define SLIM_XMLREADER_E_WOULDBLOCK	SLIM_READER_E_WOULDBLOCK
#define SLIM_XMLREADER_E_EOF	SLIM_READER_E_EOF
#define SLIM_XMLREADER_E_NOMEM	SLIM_READER_E_NOMEM
#define SLIM_XMLREADER_E_GENERIC	SLIM_READER_E_GENERIC

	SLIM_XMLREADER_E_START = SLIM_READER_EXCEPTIONS,
	SLIM_XMLREADER_E_CONTINUE, /* caller can continue processing */
	SLIM_XMLREADER_E_NOT_RECOGNIZED,
	SLIM_XMLREADER_E_NOT_SUPPORTED,
	SLIM_XMLREADER_E_PARSE,
	SLIM_XMLREADER_EXCEPTIONS
};

/* Standard features/properties(http://xml.org/sax/) */
typedef struct TXMLReader_StdFeature_ TXMLReader_StdFeature;
struct TXMLReader_StdFeature_ {
	/* slim_bool fExtGEntity; */ /* external-general-entities */
	/* slim_bool fExtPEntity; */ /* external-parameter-entities */
	slim_bool fStandAlone; /* is-standalone */
	slim_bool fLexHNDL_PEntity; /* lexical-handler/parameter-entities */
	slim_bool fNameSpaces; /* namespaces */
	slim_bool fNameSpacePrefixes; /* namespace-prefixes */
	/* slim_bool fResolveDTDURIs; */ /* resolve-dtd-uris */
	slim_bool fValidation; /* validation */
};

typedef struct TXMLReader_StdProperty_ TXMLReader_StdProperty;
struct TXMLReader_StdProperty_ {
	TXMLDeclHandler *fDeclHandler; /* declaration-handler */
	TXMLLexicalHandler *fLexicalHandler; /* lexical-handler */
};

/* ACCESS original (http://access.co.jp/sax/) */
typedef struct TXMLReader_ACSFeature_ TXMLReader_ACSFeature;
struct TXMLReader_ACSFeature_ {
	slim_bool fWBXML; /* wbxml */
	slim_bool fIgnoreGrammerError; /* ignore-grammer-error */
	slim_bool fPermitInvalidReference;	/* permit-invalid-reference */
	slim_bool fResolveInternalEntity;	/* resolve-internal-entity */
};

typedef struct TXMLReader_ACSProperty_ TXMLReader_ACSProperty;
struct TXMLReader_ACSProperty_ {
	TXMLReaderCallbacks *fCallbacks; /* callbacks */
	TCDATAFormatter *fCDATAFormatter; /* cdata-formatter */
};

struct TXMLReader_ {
	TXMLReaderClass *fClass;
	TTree fTree;
	slim_pix fElementStackRoot;
	slim_pix fEmptyNSMap;
	slim_pix fNSMapOfxml;
	slim_opaque fUserData;
	slim_int fFlag;
	TXMLLocator fLocator;
	TSAXParseException *fException;
	TXMLContentHandler *fContentHandler;
	TXMLDTDHandler *fDTDHandler;
	TXMLErrorHandler *fErrorHandler;
	TXMLReader_StdProperty fStdProperty;
	TXMLReader_StdFeature fStdFeature;
	TXMLReader_ACSProperty fACSProperty;
	TXMLReader_ACSFeature fACSFeature;
	TCDATAFormatter fCDATAFormatter; /* default CDATAFormatter */
};

/* API */
#define TXMLReader_SetContentHandler(self, hndl) ((self)->fContentHandler = (hndl))
#define TXMLReader_SetDTDHandler(self, hndl) ((self)->fDTDHandler = (hndl))
#define TXMLReader_SetErrorHandler(self, hndl) ((self)->fErrorHandler = (hndl))
#define TXMLReader_GetContentHandler(self) ((self)->fContentHandler)
#define TXMLReader_GetDTDHandler(self, hndl) ((self)->fDTDHandler)
#define TXMLReader_GetErrorHandler(self) ((self)->fErrorHandler)


/*
 * TextXMLReader
 */
typedef struct TTextXMLReaderClass_ TTextXMLReaderClass;
typedef struct TTextXMLReader_ TTextXMLReader;
typedef struct TXMLTokenizeModule_  TXMLTokenizeModule;

struct TTextXMLReaderClass_ {
	TXMLReaderClass fBase;
	TXMLTokenizerClass *fTokenizerClass;
};

typedef slim_int (*XMLTokenizeModule_HandleTokenProc)(TXMLTokenizeModule *in_self, TxxToken *in_token, TXMLReaderInput *in_input);

struct TXMLTokenizeModule_ {
	slim_opaque fUserData;
	TTokenizer *fTokenizer;
	XMLTokenizeModule_HandleTokenProc fHandleToken;
	XMLTokenizeModule_HandleTokenProc fHandleInvalidToken;
};

struct TTextXMLReader_ {
	TXMLReader fBase;
	TXMLTokenizer fTokenizer;
	TXMLTokenizeModule fTokenizeModule;
};

/* API */

#define TTextXMLReader_Class(self) ((TTextXMLReaderClass *)(self)->fBase.fClass)

SLIM_END_C_LINKAGE

#endif
