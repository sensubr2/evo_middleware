
/*
	wdscxml.h
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WSGTXML_H_PRIVATE
#define SLIM_WSGTXML_H_PRIVATE

#include <slim/slim.h>
#include <slim/widget/widgetutil/signature_xml/slim_widget_signature_xml.h>

#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
SLIM_BEGIN_C_LINKAGE

/**
 * Initializes a TWidgetSignatureXMLParserClass instance
 *
 * @param  in_class  TWidgetSignatureXMLParserClass instance
 *
 * @return  None
 *
 * This API initializes a TWidgetSignatureXMLParserClass instance. This API must be called before
 * TWidgetSignatureXMLParser_Initialize() is called. WidgetSignatureXMLParser_Finalize() must be called
 * when the TWidgetSignatureXMLParserClass instance become useless.
 */
void WidgetSignatureXMLParser_Initialize(TWidgetSignatureXMLParserClass *in_class);

/**
 * Finalizes a TWidgetSignatureXMLParserClass instance
 *
 * @param  in_class  TWidgetSignatureXMLParserClass instance
 *
 * @return  None
 */
void WidgetSignatureXMLParser_Finalize(TWidgetSignatureXMLParserClass *in_class);

/* TWidgetSignatureReferenceXMLInfo */

struct TWidgetSignatureReferenceXMLInfo_ {
	TString fURI;				/* XPath: /Signature/SignedInfo/Reference/@URI */
	slim_int fDigestMethod;		/* XPath: /Signature/SignedInfo/Reference/DigestMethod/@Algorithm */
	slim_byte *fDigestValue;	/* XPath: /Signature/SignedInfo/Reference/DigestValue.text() */
	slim_int fDigestValueLen;	/* XPath: number(/Signature/SignedInfo/Reference/DigestValue.text()) */
};
typedef struct TWidgetSignatureReferenceXMLInfo_ TWidgetSignatureReferenceXMLInfo;

/**
 * Check digest of a supplied data.
 *
 * @param       self        TWidgetSignatureReferenceXMLInfo
 * @param[in]   in_data     Data to be checked (sub-string)
 * @param[in]   in_data_len Length of 'in_data' (bytes)
 *
 * @retval  SLIM_E_OK       Check OK
 * @retval  SLIM_E_INVAL    Check NG
 * @retval  SLIM_E_NOMEM    Memory shortage
 * @retval  SLIM_E_GENERIC  'self' has unknown digest algorithm
 *
 * Calculates digest of 'in_data' with the degest algorithm 'self'
 * has, and compares it to the digest value 'self' has.
 */
slim_int TWidgetSignatureRefernceXMLInfo_CheckDigest(TWidgetSignatureReferenceXMLInfo *self, slim_byte *in_data, slim_int in_data_len);

/*
 * TWidgetSignatureXMLInfo contains information about signature.xml of a widget content.
 */
struct TWidgetSignatureXMLInfo_ {
	slim_int fCanonicalizationMethod;	/* XPath: /Signature/SignedInfo/CanonicalizedMethod/@Algorithm */
	slim_int fSignatureMethod;			/* XPath: /Signature/SignedInfo/SignatureMethod/@Algorithm */
	slim_int fReferences;				/* XPath: number(/Signature/SignedInfo/Reference) */
	slim_vhandle fReferenceList;		/* XPath: /Signature/SignedInfo/Reference */
	TXMLWStringOutput fCanonicalizedString;
	slim_char *fSignedInfo;				/* XPath: /Signature/SignedInfo */
	slim_int fSignedInfoLen;
	slim_byte *fSignatureValue;			/* XPath: /Signature/SignatureValue[1].text() */
	slim_int fSignatureValueLen;		/* XPath: number(/Signature/SignatureValue[1].text()) */
	TCertList fCertList;				/* XPath: /Signature/KeyInfo/X509Data/X509Certificate.text() */
};
typedef struct TWidgetSignatureXMLInfo_ TWidgetSignatureXMLInfo;

/**
 * Initializes a TWidgetSignatureXMLInfo instance
 *
 * @param  self  TWidgetSignatureXMLInfo instance
 *
 * @retval  SLIM_E_OK 
 * @retval  SLIM_E_NOMEM    Memory shortage
 *
 * It is necessary to call this API in order to initialize the TWidgetSignatureXMLInfo instance before
 * using the instance.
 */
slim_int TWidgetSignatureXMLInfo_Initialize(TWidgetSignatureXMLInfo *self);

/**
 * Finalizes a TWidgetSignatureXMLInfo instance
 *
 * @param  self  TWidgetSignatureXMLInfo instance
 *
 * @return  None
 *
 * It is necessary to call this API in order to finalize the TWidgetSignatureXMLInfo instance when the
 * instance is useless.
 */
void TWidgetSignatureXMLInfo_Finalize(TWidgetSignatureXMLInfo *self);

/**
 * @retval  SLIM_E_OK     Successed
 * @retval  SLIM_E_INVAL  Invalid index
 */
slim_int TWidgetSignatureXMLInfo_GetReferenceXMLInfo(TWidgetSignatureXMLInfo *self, slim_int in_index,
	TWidgetSignatureReferenceXMLInfo *out_reference);

slim_int TWidgetSignatureXMLInfo_CheckSignatureInfo(TWidgetSignatureXMLInfo *self);

/**
 * Find index of Reference information by URI.
 *
 * @param       self        TWidgetSignatureXMLInfo instance
 * @param[in]   in_uri      URI (sub-string)
 * @param[in]   in_uri_len  Length of 'in_uri' (bytes)
 * @param[out]  out_index   The index of Reference information
 *
 * @retval  != slim_false  Found
 * @retval  == slim_false  Not found
 *
 * If 'out_index' != slim_nil, this function returns the index of
 * Reference information in which URI matched by 'in_uri'.
 * The comparison of 'in_uri' and URI in Reference information is
 * operated in as-is basis, that is, this function does not do the
 * charset conversion from CP437 to UTF-8 specified in W3C "Widgets
 * 1.0: Digital Signature".
 *
 */
slim_bool TWidgetSignatureXMLInfo_FindReferenceOf(TWidgetSignatureXMLInfo *self, slim_char *in_uri, slim_int in_uri_len, slim_int *out_index);

/* TWidgetSignatureXMLParser */

struct TWidgetSignatureXMLParser_ {
	TWidgetSignatureXMLParserClass *fClass;
	slim_int fState;
	slim_int fFlag;
	slim_int fReferenceFlag;
	slim_pix fUnknownSubRootPix;
	slim_int fPrevState;
	TFixedString fEmptyNSURI;
	slim_char *fSignedInfo;
	TTextXMLReader fReader;
	TXMLReaderInput fReaderInput;
	TXMLContentHandler fContentHandler;
	TWidgetSignatureXMLInfo *fSignatureXMLInfo;
	slim_bool fInSignedInfo;
	TXMLWriter fWriter;
};
typedef struct TWidgetSignatureXMLParser_ TWidgetSignatureXMLParser;

/**
 * Initializes a TWidgetSignatureXMLParser instance
 *
 * @param      self      TWidgetSignatureXMLParser instance
 * @param[in]  in_class  TWidgetSignatureXMLParserClass instance
 *
 * @retval  slim_true   Succeeded
 * @retval  slim_false  Failed
 *
 * This API initializes a TWidgetSignatureXMLParser instance. This API must be called before
 * TWidgetSignatureXMLParser_Parse() is called.
 *
 * Before calling this API, in_class must be initialized by caller.
 *
 * TWidgetSignatureXMLParser_Finalize() must be called when the TWidgetSignatureXMLParser instance become
 * useless.
 */
slim_bool TWidgetSignatureXMLParser_Initialize(TWidgetSignatureXMLParser *self, TWidgetSignatureXMLParserClass *in_class);

/**
 * Finalizes a TWidgetSignatureXMLParser instance
 *
 * @param  self  TWidgetSignatureXMLParser instance
 *
 * @return  None
 */
void TWidgetSignatureXMLParser_Finalize(TWidgetSignatureXMLParser *self);

/**
 * Parses a signature.xml text
 *
 * @param       self      TWidgetSignatureXMLParser instance
 * @param[in]   in_str    signature.xml text
 * @param[in]   in_len    Length of signature.xml text (bytes)
 * @param[out]  out_info  TWidgetSignatureXMLInfo instance
 *
 * @retval  SLIM_E_OK  Succeeded
 *
 * This API parses a config.xml text.
 */
slim_int TWidgetSignatureXMLParser_Parse(TWidgetSignatureXMLParser *self, slim_char *in_str, slim_int in_len,
	slim_int in_charset, TWidgetSignatureXMLInfo *out_info);

/* ALGORITHM */

enum {
	SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN = 0,
	SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N,					/* http://www.w3.org/TR/2001/REC-xml-c14n-20010315 */
	SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N_WITH_COMMENTS,	/* http://www.w3.org/TR/2001/REC-xml-c14n-20010315#WithComments */
	SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_EXCLUSIVE_C14N,		/* http://www.w3.org/2001/10/xml-exc-c14n# */
	SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_DSA_SHA1,						/* http://www.w3.org/2000/09/xmldsig#dsa-sha1 */
	SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1,						/* http://www.w3.org/2000/09/xmldsig#rsa-sha1 */
	SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA256,					/* http://www.w3.org/2001/04/xmldsig-more#rsa-sha256 */
	SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1,							/* http://www.w3.org/2000/09/xmldsig#sha1 */
	SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA256,							/* http://www.w3.org/2001/04/xmlenc#sha256 */
	SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHMS
};

struct TWidgetSignatureXMLParser_TokenStartElement_ {
	slim_split_ss *fNamespaceURI;
	slim_split_ss *fLocalName;
	slim_split_ss *fQName;
	TXMLAttributes *fAttributes;
};
typedef struct TWidgetSignatureXMLParser_TokenStartElement_ TWidgetSignatureXMLParser_TokenStartElement;

struct TWidgetSignatureXMLParser_TokenEndElement_ {
	slim_split_ss *fNamespaceURI;
	slim_split_ss *fLocalName;
	slim_split_ss *fQName;
};
typedef struct TWidgetSignatureXMLParser_TokenEndElement_ TWidgetSignatureXMLParser_TokenEndElement;

struct TWidgetSignatureXMLParser_TokenCharacters_ {
	slim_split_ss fText;
};
typedef struct TWidgetSignatureXMLParser_TokenCharacters_ TWidgetSignatureXMLParser_TokenCharacters;

struct TWidgetSignatureXMLParser_TokenIgnorableWhiteSpace_ {
	slim_split_ss fWhiteSpace;
};
typedef struct TWidgetSignatureXMLParser_TokenIgnorableWhiteSpace_ TWidgetSignatureXMLParser_TokenIgnorableWhiteSpace;

struct TWidgetSignatureXMLParser_TokenInfo_ {
	slim_int fType;
	union {
		TWidgetSignatureXMLParser_TokenStartElement uStartElement;
		TWidgetSignatureXMLParser_TokenEndElement uEndElement;
		TWidgetSignatureXMLParser_TokenCharacters uCharacters;
		TWidgetSignatureXMLParser_TokenIgnorableWhiteSpace uIgnorableWhiteSpace;
	} u;
};
typedef struct TWidgetSignatureXMLParser_TokenInfo_ TWidgetSignatureXMLParser_TokenInfo;

enum {
	SLIM_WIDGET_SIGNATURE_PARSER_TOKEN_TYPE_STARTELEMENT = 0,
	SLIM_WIDGET_SIGNATURE_PARSER_TOKEN_TYPE_ENDELEMENT,
	SLIM_WIDGET_SIGNATURE_PARSER_TOKEN_TYPE_CHARACTERS,
	SLIM_WIDGET_SIGNATURE_PARSER_TOKEN_TYPE_IGNORABLEWHITESPACE,
	SLIM_WIDGET_SIGNATURE_PARSER_TOKEN_TYPES
};

SLIM_END_C_LINKAGE
#endif /* SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE */

#endif /* SLIM_WSGTXML_H_PRIVATE */
