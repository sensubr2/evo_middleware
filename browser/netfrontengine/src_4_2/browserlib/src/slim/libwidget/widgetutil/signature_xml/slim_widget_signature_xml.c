/*
	nf_widget_signature_xml.c
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/widget/widgetutil/widgetutil.h>
#include <slim/private/widget/widgetutil/signature_xml/wsgtxml.h>
#include <slim/private/widget/widgetutil/signature_xml/wsgtel.h>
#include <slim/private/widget/widgetutil/signature_xml/wsgtelid.h>
#include <slim/private/widget/widgetutil/signature_xml/wsgtat.h>
#include <slim/private/widget/widgetutil/signature_xml/wsgtatid.h>

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
SLIM_API void
TWidgetSignatureCNInfo_Initialize(TWidgetSignatureCNInfo *self)
{
	self->fKeyCN = slim_nil;
	self->fKeyRootCN = slim_nil;
}

SLIM_API void
TWidgetSignatureCNInfo_Finalize(TWidgetSignatureCNInfo *self)
{
	if (self->fKeyCN) {
		TString_Delete(self->fKeyCN);
		self->fKeyCN = slim_nil;
	}
	if (self->fKeyRootCN) {
		TString_Delete(self->fKeyRootCN);
		self->fKeyRootCN = slim_nil;
	}
}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE

/* C14N */
static slim_int
WidgetSignatureXMLParser_ConvertWriterRetcode(slim_int in_ret) {
	switch(in_ret) {
	case SLIM_E_OK:
			return SLIM_SAXHNDL_E_OK;
	case SLIM_E_NOMEM:
			return SLIM_SAXHNDL_E_NOMEM;
	case SLIM_E_INVAL:
			return SLIM_SAXHNDL_E_PARSE;
	default:
		return SLIM_SAXHNDL_E_GENERIC;
	}
}

static slim_int
TWidgetSignatureXMLParser_AppendCanonicalizedString(TWidgetSignatureXMLParser *self, TWidgetSignatureXMLParser_TokenInfo in_token) 
{
	slim_int ret;
	slim_int i, attr_length;
	slim_char *localname;
	slim_char *value;
	slim_int localname_len, value_len;
	TWidgetSignatureXMLElementInfo *info;
	slim_bool ok;

	ret = SLIM_SAXHNDL_E_OK;
	switch(in_token.fType) {
	case SLIM_WIDGET_SIGNATURE_PARSER_TOKEN_TYPE_STARTELEMENT:
		ret = TXMLWriter_StartElementSS(self->fWriter,in_token.u.uStartElement.fNamespaceURI->s,
			                            in_token.u.uStartElement.fNamespaceURI->len,
										in_token.u.uStartElement.fLocalName->s,in_token.u.uStartElement.fLocalName->len);
		ret = WidgetSignatureXMLParser_ConvertWriterRetcode(ret);
		if (SLIM_SAXHNDL_E_OK != ret) {
			break;
		}

		info = WidgetSignatureXMLElementInfo_CaseFindSS(in_token.u.uStartElement.fLocalName->s,
			                                            in_token.u.uStartElement.fLocalName->len);
		if (info != slim_nil && info->fBase.fID == SLIM_TKID_WSGTEL_SignedInfo) {
			if (in_token.u.uStartElement.fNamespaceURI->len != 0) {
				ret = TXMLWriter_AddNamespaceSS(self->fWriter,in_token.u.uStartElement.fNamespaceURI->s,
					                            in_token.u.uStartElement.fNamespaceURI->len,slim_nil,0);
				ret = WidgetSignatureXMLParser_ConvertWriterRetcode(ret);
				if (SLIM_SAXHNDL_E_OK != ret) {
					break;
				}
			}
		}

		attr_length = TXMLAttributes_GetLength(in_token.u.uStartElement.fAttributes);
		if (attr_length <= 0) {
			break;
		}
		ok = TXMLAttributes_StartRead(in_token.u.uStartElement.fAttributes);
		if (!ok) {
			ret = SLIM_SAXHNDL_E_NOMEM;
			break;
		}
		for(i = 0; i < attr_length; i++) {
			localname = slim_nil;
			value = slim_nil;
			localname_len = 0;
			value_len = 0;
			ok = TXMLAttributes_GetLocalName(in_token.u.uStartElement.fAttributes, i, &localname, &localname_len);
			if (!ok) {
				ret = SLIM_SAXHNDL_E_NOMEM;
				break;
			}
			ok = TXMLAttributes_GetValue(in_token.u.uStartElement.fAttributes, i, &value, &value_len);
			if (!ok) {
				ret = SLIM_SAXHNDL_E_NOMEM;
				break;
			}
			ret = TXMLWriter_AddAttributeSSX(self->fWriter,in_token.u.uStartElement.fNamespaceURI->s,
								in_token.u.uStartElement.fNamespaceURI->len, localname, localname_len,
								value, value_len, slim_false);
			ret = WidgetSignatureXMLParser_ConvertWriterRetcode(ret);
			if (SLIM_SAXHNDL_E_OK != ret) {
				break;
			}
		}
		TXMLAttributes_EndRead(in_token.u.uStartElement.fAttributes);
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_TOKEN_TYPE_ENDELEMENT:
		ret = TXMLWriter_EndElement(self->fWriter);
		ret = WidgetSignatureXMLParser_ConvertWriterRetcode(ret);
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_TOKEN_TYPE_CHARACTERS:
	case SLIM_WIDGET_SIGNATURE_PARSER_TOKEN_TYPE_IGNORABLEWHITESPACE:
		ret = TXMLWriter_AddTextSS(self->fWriter, in_token.u.uCharacters.fText.s, in_token.u.uCharacters.fText.len);
		ret = WidgetSignatureXMLParser_ConvertWriterRetcode(ret);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	return ret;
}

/* TWidgetSignatureReferenceXMLInfo */

slim_int
TWidgetSignatureRefernceXMLInfo_CheckDigest(TWidgetSignatureReferenceXMLInfo *self, slim_byte *in_data, slim_int in_data_len)
{
	slim_int algo;
	TMD md;
	slim_byte *digest;
	slim_bool match;

	SLIM_ASSERT(in_data_len >= 0);

	switch (self->fDigestMethod) {
	case SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1:
		algo = SLIM_CRYPT_MD_ALGO_SHA1;
		if (self->fDigestValueLen != SLIM_CRYPT_SHS_DIGESTSIZE) {
			return SLIM_E_INVAL;
		}
		digest = slim_memory_alloc(SLIM_CRYPT_SHS_DIGESTSIZE);
		if (digest == slim_nil) {
			return SLIM_E_NOMEM;
		}
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA256:
		algo = SLIM_CRYPT_MD_ALGO_SHA256;
		if (self->fDigestValueLen != SLIM_CRYPT_SHA256_DIGESTSIZE) {
			return SLIM_E_INVAL;
		}
		digest = slim_memory_alloc(SLIM_CRYPT_SHA256_DIGESTSIZE);
		if (digest == slim_nil) {
			return SLIM_E_NOMEM;
		}
		break;
	default:
		return SLIM_E_GENERIC;
	}

	if (!TMD_Initialize(&md, algo)) {
		slim_memory_free(digest);
		return SLIM_E_GENERIC;
	}
	TMD_Generate(&md, in_data, in_data_len, digest);
	match = (slim_memcmp(self->fDigestValue, digest, self->fDigestValueLen) == 0);
	TMD_Finalize(&md);

	slim_memory_free(digest);

	return match ? SLIM_E_OK : SLIM_E_INVAL;
}

/* TWidgetSignatureXMLInfo */

static void
TWidgetSignatureReferenceXMLInfo_Clear(TWidgetSignatureReferenceXMLInfo *self)
{
	if (self->fURI != slim_nil) {
		TString_Delete(self->fURI);
	}
	self->fURI = slim_nil;

	self->fDigestMethod = SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN;

	if (self->fDigestValue != slim_nil) {
		slim_memory_free(self->fDigestValue);
	}
	self->fDigestValue = slim_nil;
	self->fDigestValueLen = 0;
}

static void
TWidgetSignatureXMLInfo_Clear(TWidgetSignatureXMLInfo *self)
{
	slim_int i;
	TWidgetSignatureReferenceXMLInfo *reference;

	self->fCanonicalizationMethod = SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN;

	self->fSignatureMethod = SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN;

	if (self->fReferenceList != slim_nil) {
		reference = slim_vhandle_lock(self->fReferenceList);
		for (i = 0; i < self->fReferences; i++) {
			TWidgetSignatureReferenceXMLInfo_Clear(&reference[i]);
		}
		slim_vhandle_unlock(self->fReferenceList);
		slim_vhandle_free(self->fReferenceList);
	}
	self->fReferences = 0;
	self->fReferenceList = slim_nil;

	if (self->fCanonicalizedString != slim_nil) {
		TXMLWStringOutput_Delete(self->fCanonicalizedString);
	}
	if (self->fSignedInfo != slim_nil) {
		slim_memory_free(self->fSignedInfo);
	}
	self->fSignedInfoLen = 0;
	self->fSignedInfo = slim_nil;

	if (self->fSignatureValue != slim_nil) {
		slim_memory_free(self->fSignatureValue);
	}
	self->fSignatureValue = slim_nil;
	self->fSignatureValueLen = 0;

	if (self->fCertList != slim_nil) {
		TCertList_Delete(self->fCertList);
	}
	self->fCertList = slim_nil;
}

slim_int
TWidgetSignatureXMLInfo_Initialize(TWidgetSignatureXMLInfo *self)
{
	slim_memset(self, 0, sizeof(TWidgetSignatureXMLInfo));
	self->fCanonicalizedString = XMLWStringOutput_New();
	if (self->fCanonicalizedString == slim_nil) {
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

void
TWidgetSignatureXMLInfo_Finalize(TWidgetSignatureXMLInfo *self)
{
	TWidgetSignatureXMLInfo_Clear(self);
}

slim_int
TWidgetSignatureXMLInfo_GetReferenceXMLInfo(TWidgetSignatureXMLInfo *self, slim_int in_index,
	TWidgetSignatureReferenceXMLInfo *out_reference)
{
	TWidgetSignatureReferenceXMLInfo *reference;

	SLIM_ASSERT(out_reference != slim_nil);

	if (in_index < 0 || in_index >= self->fReferences) {
		return SLIM_E_INVAL;
	}

	if (self->fReferenceList == slim_nil) {
		return SLIM_E_INVAL;
	}

	reference = slim_vhandle_lock(self->fReferenceList);
	slim_memcpy(out_reference, &reference[in_index], sizeof(TWidgetSignatureReferenceXMLInfo));
	slim_vhandle_unlock(self->fReferenceList);

	return SLIM_E_OK;
}

slim_bool
TWidgetSignatureXMLInfo_FindReferenceOf(TWidgetSignatureXMLInfo *self, slim_char *in_uri, slim_int in_uri_len, slim_int *out_index)
{
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int i, result;

	SLIM_ASSERT(in_uri != slim_nil && in_uri_len > 0);

	if (self->fReferences == 0 || self->fReferenceList == slim_nil) {
		return slim_false;
	}

	for (i = 0; i < self->fReferences; i++) {
		result = TWidgetSignatureXMLInfo_GetReferenceXMLInfo(self, i, &reference);
		if (result != SLIM_E_OK) {
			return slim_false;
		}
		if (TString_EqualSS(reference.fURI, in_uri, in_uri_len)) {
			if (out_index != slim_nil) {
				*out_index = i;
			}
			return slim_true;
		}
	}

	return slim_false;
}

slim_int
TWidgetSignatureXMLInfo_CheckSignatureInfo(TWidgetSignatureXMLInfo *self)
{
	TWidgetSignatureReferenceXMLInfo reference;
	slim_int i, result;
	slim_char *canonicalized_string;
	slim_int canonicalized_string_len;

	switch (self->fCanonicalizationMethod) {
	case SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_EXCLUSIVE_C14N:
	case SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N:
		break;
	default:
		return SLIM_E_INVAL;
	}

	if (self->fReferenceList == slim_nil ||
		self->fReferences <= 0 ||
		self->fSignedInfo == slim_nil ||
		self->fSignedInfoLen <= 0 ||
		self->fSignatureValue == slim_nil ||
		self->fCertList == slim_nil) {
		return SLIM_E_INVAL;
	}
	
	switch (self->fSignatureMethod) {
	case SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1:
	case SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA256:
		break;
	default:
		return SLIM_E_INVAL;
	}

	TXMLWStringOutput_LockString(self->fCanonicalizedString, &canonicalized_string, &canonicalized_string_len);
	if (canonicalized_string == slim_nil) {
		TXMLWStringOutput_UnlockString(self->fCanonicalizedString);
		return SLIM_E_INVAL;
	}
	TXMLWStringOutput_UnlockString(self->fCanonicalizedString);

	for (i = 0; i < self->fReferences; i++) {
		result = TWidgetSignatureXMLInfo_GetReferenceXMLInfo(self, i, &reference);
		if (result != SLIM_E_OK) {
			return SLIM_E_INVAL;
		}
		if (reference.fURI == slim_nil ||
			reference.fDigestValue == slim_nil) {
			return SLIM_E_INVAL;
		}
		switch (reference.fDigestMethod) {
		case SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1:
		case SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA256:
			break;
		default:
			return SLIM_E_INVAL;
		}
	}
	return SLIM_E_OK;
}

/* TWidgetSignatureXMLParserClass */

enum {
	SLIM_WIDGET_SIGNATURE_PARSER_STATE_NONE = 0,
	SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE,
	SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO,
	SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO_CANONICALIZATIONMETHOD,
	SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO_SIGNATUREMETHOD,
	SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO_REFERENCE,
	SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO_REFERENCE_DIGESTMETHOD,
	SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO_REFERENCE_DIGESTVALUE,
	SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNATUREVALUE,
	SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_KEYINFO,
	SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_KEYINFO_X509DATA,
	SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_KEYINFO_X509DATA_X509CERTIFICATE,
	SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_IGNORE_ELEMENTS,
	SLIM_WIDGET_SIGNATURE_PARSER_STATES
};

enum {
	SLIM_WIDGET_SIGNATURE_PARSER_FOUND_SIGNATURE               = 0x00000001,
	SLIM_WIDGET_SIGNATURE_PARSER_FOUND_SIGNEDINFO              = 0x00000002,
	SLIM_WIDGET_SIGNATURE_PARSER_FOUND_CANONICALIZATIONMETHOD  = 0x00000004,
	SLIM_WIDGET_SIGNATURE_PARSER_FOUND_SIGNATUREMETHOD         = 0x00000008,
	SLIM_WIDGET_SIGNATURE_PARSER_FOUND_REFERENCE               = 0x00000010,
	SLIM_WIDGET_SIGNATURE_PARSER_FOUND_SIGNATUREVALUE          = 0x00000020,
	SLIM_WIDGET_SIGNATURE_PARSER_FOUND_KEYINFO                 = 0x00000040,
	SLIM_WIDGET_SIGNATURE_PARSER_FOUND_X509DATA                = 0x00000080,
	SLIM_WIDGET_SIGNATURE_PARSER_FOUND_X509CERTIFICATE         = 0x00000100,
	SLIM_WIDGET_SIGNATURE_PARSER_FOUNDMASK                     = 0x000001ff,
	SLIM_WIDGET_SIGNATURE_PARSER_FOUND_tail		/* Don't use it. It's a dummy symbol. */
};

enum {
	SLIM_WIDGET_SIGNATURE_PARSER_FOUND_REFERENCE_DIGESTMETHOD            = 0x00000001,
	SLIM_WIDGET_SIGNATURE_PARSER_FOUND_REFERENCE_DIGESTVALUE             = 0x00000002,
	SLIM_WIDGET_SIGNATURE_PARSER_FOUND_REFERENCE_tail
};

#define SIGNATURE_ALGORITHM_CANONICALIZATION_C14N SLIM_T("http://www.w3.org/TR/2001/REC-xml-c14n-20010315")
#define SIGNATURE_ALGORITHM_CANONICALIZATION_C14N_WITH_COMMENTS SLIM_T("http://www.w3.org/TR/2001/REC-xml-c14n-20010315#WithComments")
#define SIGNATURE_ALGORITHM_SIGNATURE_DSA_SHA1 SLIM_T("http://www.w3.org/2000/09/xmldsig#dsa-sha1")
#define SIGNATURE_ALGORITHM_SIGNATURE_RSA_SHA1 SLIM_T("http://www.w3.org/2000/09/xmldsig#rsa-sha1")
#define SIGNATURE_ALGORITHM_DIGEST_SHA1 SLIM_T("http://www.w3.org/2000/09/xmldsig#sha1")
#define SIGNATURE_ALGORITHM_SIGNATURE_RSA_SHA256 SLIM_T("http://www.w3.org/2001/04/xmldsig-more#rsa-sha256")
#define SIGNATURE_ALGORITHM_DIGEST_SHA256 SLIM_T("http://www.w3.org/2001/04/xmlenc#sha256")
#define SIGNATURE_ALGORITHM_CANONICALIZATION_EXCLUSIVE_C14N SLIM_T("http://www.w3.org/2001/10/xml-exc-c14n#")

static slim_int
WidgetSignatureXMLParser_MakeAttrString(TXMLAttributes *in_attr, TFixedString in_ns_uri,
	slim_char *in_name, slim_int in_len, slim_bool in_optional, TString *out_value)
{
	slim_bool ok;
	slim_int result;
	slim_int index;
	slim_split_ss name, value;
	TString str;

	result = SLIM_SAXHNDL_E_GENERIC;
	SLIM_SPLIT_SS_SET(name, in_name, in_len);

	/*
	 * Don't call TXMLAttributes_StartRead() before TXMLAttributes_GetIndex().
	 * TXMLAttributes_GetIndex() calls TXMLAttributes_EndRead() internally, therefore,
	 * TXMLAttributes_GetValue() fails.
	 */

	index = TXMLAttributes_GetIndex(in_attr, in_ns_uri, &name);
	if (index < 0) {
		if (in_optional) {
			return SLIM_SAXHNDL_E_OK;
		}
		return SLIM_SAXHNDL_E_PARSE;
	}

	ok = TXMLAttributes_StartRead(in_attr);
	if (!ok) {
		return SLIM_SAXHNDL_E_NOMEM;
	}

	ok = TXMLAttributes_GetValue(in_attr, index, &value.s, &value.len);
	if (!ok) {
		result = SLIM_SAXHNDL_E_GENERIC;
		goto end;
	}

	slim_ss_zapwhite(&value.s, &value.len);

	str = String_NewSS(value.s, value.len);
	if (str == slim_nil) {
		result = SLIM_SAXHNDL_E_NOMEM;
		goto end;
	}

	*out_value = str;
	result = SLIM_SAXHNDL_E_OK;

end:
	TXMLAttributes_EndRead(in_attr);

	return result;
}

static slim_int
TWidgetSignatureXMLParser_HandleSignedInfoElement(TWidgetSignatureXMLParser *self, slim_bool in_start)
{
	TTextXMLReader *reader = (TTextXMLReader *)&self->fReader.fBase;
	TXMLTokenizeModule *module = &reader->fTokenizeModule;
	TTokenizer *tokenizer = module->fTokenizer;
	TWidgetSignatureXMLInfo *info = self->fSignatureXMLInfo;
	TxxToken *token;
	slim_char *signed_info;
	slim_int len;

	SLIM_ASSERT((in_start && self->fSignedInfo == slim_nil) || (!in_start && self->fSignedInfo != slim_nil));
	SLIM_ASSERT(info->fSignedInfo == slim_nil);

	token = TTokenizer_CurrentToken(tokenizer);
	SLIM_ASSERT(token != slim_nil);
	if (in_start) { /* start element */
		self->fSignedInfo = token->fWhole.s;
	} else { /* end elelment */
		len = token->fWhole.s + token->fWhole.len - self->fSignedInfo;
		signed_info = slim_memory_alloc(len);
		if (signed_info == slim_nil) {
			info->fSignedInfo = slim_nil;
			info->fSignedInfoLen = 0;
			return SLIM_SAXHNDL_E_NOMEM;
		}
		slim_memcpy(signed_info, self->fSignedInfo, len);
		info->fSignedInfo = signed_info;
		info->fSignedInfoLen = len;
	}

	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TWidgetSignatureXMLParser_HandleCanonicalizationMethodElement(TWidgetSignatureXMLParser *self, TXMLAttributes *in_attr)
{
	TString algorithm = slim_nil;
	slim_int result;

	result = WidgetSignatureXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WSGTAT_Algorithm, SLIM_TKLEN_WSGTAT_Algorithm, slim_true, &algorithm);

	if (result != SLIM_SAXHNDL_E_OK || algorithm == slim_nil) {
		return result;
	}

	if (TString_EqualCS(algorithm, SIGNATURE_ALGORITHM_CANONICALIZATION_C14N)) {
		self->fSignatureXMLInfo->fCanonicalizationMethod = SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N;
	} else if (TString_EqualCS(algorithm, SIGNATURE_ALGORITHM_CANONICALIZATION_C14N_WITH_COMMENTS)) {
		self->fSignatureXMLInfo->fCanonicalizationMethod = SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N_WITH_COMMENTS;
	} else if (TString_EqualCS(algorithm, SIGNATURE_ALGORITHM_CANONICALIZATION_EXCLUSIVE_C14N)) {
		self->fSignatureXMLInfo->fCanonicalizationMethod = SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_EXCLUSIVE_C14N;
	} else {
		self->fSignatureXMLInfo->fCanonicalizationMethod = SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN;
	}

	TString_Delete(algorithm);

	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TWidgetSignatureXMLParser_HandleSignatureMethodElement(TWidgetSignatureXMLParser *self, TXMLAttributes *in_attr)
{
	TString algorithm = slim_nil;
	slim_int result;

	result = WidgetSignatureXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WSGTAT_Algorithm, SLIM_TKLEN_WSGTAT_Algorithm, slim_true, &algorithm);

	if (result != SLIM_SAXHNDL_E_OK || algorithm == slim_nil) {
		return result;
	}

	if (TString_EqualCS(algorithm, SIGNATURE_ALGORITHM_SIGNATURE_DSA_SHA1)) {
		self->fSignatureXMLInfo->fSignatureMethod = SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_DSA_SHA1;
	} else if (TString_EqualCS(algorithm, SIGNATURE_ALGORITHM_SIGNATURE_RSA_SHA1)) {
		self->fSignatureXMLInfo->fSignatureMethod = SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1;
	} else if (TString_EqualCS(algorithm, SIGNATURE_ALGORITHM_SIGNATURE_RSA_SHA256)) {
		self->fSignatureXMLInfo->fSignatureMethod = SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA256;
	} else {
		self->fSignatureXMLInfo->fSignatureMethod = SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN;
	}

	TString_Delete(algorithm);

	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TWidgetSignatureXMLParser_HandleReferenceElement(TWidgetSignatureXMLParser *self, TXMLAttributes *in_attr)
{
	TWidgetSignatureReferenceXMLInfo *reference;
	slim_bool ok;
	slim_int result;

	if (self->fSignatureXMLInfo->fReferenceList == slim_nil) {
		self->fSignatureXMLInfo->fReferenceList = slim_vhandle_alloc(sizeof(TWidgetSignatureReferenceXMLInfo));
		if (self->fSignatureXMLInfo->fReferenceList == slim_nil) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		self->fSignatureXMLInfo->fReferences = 1;
	} else {
		ok = slim_vhandle_realloc(self->fSignatureXMLInfo->fReferenceList,
			sizeof(TWidgetSignatureReferenceXMLInfo) * (self->fSignatureXMLInfo->fReferences + 1));
		if (!ok) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		self->fSignatureXMLInfo->fReferences++;
	}

	reference = slim_vhandle_lock(self->fSignatureXMLInfo->fReferenceList);
	reference += (self->fSignatureXMLInfo->fReferences - 1);
	slim_memset(reference, 0, sizeof(TWidgetSignatureReferenceXMLInfo));

	result = WidgetSignatureXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WSGTAT_URI, SLIM_TKLEN_WSGTAT_URI, slim_true, &reference->fURI);

	slim_vhandle_unlock(self->fSignatureXMLInfo->fReferenceList);

	return result;
}

static slim_int
TWidgetSignatureXMLParser_HandleDigestMethodElement(TWidgetSignatureXMLParser *self, TXMLAttributes *in_attr)
{
	TWidgetSignatureReferenceXMLInfo *reference;
	TString algorithm = slim_nil;
	slim_int result;

	result = WidgetSignatureXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WSGTAT_Algorithm, SLIM_TKLEN_WSGTAT_Algorithm, slim_true, &algorithm);

	if (result != SLIM_SAXHNDL_E_OK || algorithm == slim_nil) {
		return result;
	}
	reference = slim_vhandle_lock(self->fSignatureXMLInfo->fReferenceList);
	reference += (self->fSignatureXMLInfo->fReferences - 1);
	if (TString_EqualCS(algorithm, SIGNATURE_ALGORITHM_DIGEST_SHA1)) {
		reference->fDigestMethod = SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1;
	} else if (TString_EqualCS(algorithm, SIGNATURE_ALGORITHM_DIGEST_SHA256)) {
			reference->fDigestMethod = SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA256;
	} else {
		reference->fDigestMethod = SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_UNKNOWN;
	}
	slim_vhandle_unlock(self->fSignatureXMLInfo->fReferenceList);

	TString_Delete(algorithm);

	return result;
}

static slim_pix
TWidgetSignatureXMLParser_CurrentElementPix(TWidgetSignatureXMLParser *self)
{
	return TTree_FirstChild(&self->fReader.fBase.fTree, self->fReader.fBase.fElementStackRoot);
}

#define WidgetSignatureXMLParser_IsXMLSignatureNS(ns)							\
	slim_ss_streq_cs((ns)->s, (ns)->len, SLIM_T("http://www.w3.org/2000/09/xmldsig#"))
#define WidgetSignatureXMLParser_IsXMLSignaturePropertiesNS(ns)							\
	slim_ss_streq_cs((ns)->s, (ns)->len, SLIM_T("http://www.w3.org/2009/xmldsig-properties"))

static slim_int
WidgetSignatureXMLContentHandler_StartElement(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname,
	TXMLAttributes *in_attr)
{
	slim_int result;
	TWidgetSignatureXMLParser *parser;
	TWidgetSignatureXMLElementInfo *info;
	TWidgetSignatureXMLParser_TokenInfo token_info;
	TWidgetSignatureXMLParser_TokenStartElement start_elem;

	token_info.fType = SLIM_WIDGET_SIGNATURE_PARSER_TOKEN_TYPE_STARTELEMENT;
	start_elem.fNamespaceURI = in_namespace_uri;
	start_elem.fLocalName = in_local_name;
	start_elem.fQName = in_qname;
	start_elem.fAttributes = in_attr;
	token_info.u.uStartElement = start_elem;

	result = SLIM_SAXHNDL_E_OK;

	parser = (TWidgetSignatureXMLParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	if (in_namespace_uri != slim_nil) {
		if (in_namespace_uri->len == 0) {
			/*
			 * No namespace URI is specified.
			 * In this case, we treat it as an element belonging to the W3C xmldsig NS.
			 *
			 * NF3 XML Reader API specification describes that in_uri of
			 * TXMLContentHandlerClass.fStartElement is equal to slim_nil when no namespace
			 * URI. But non-nil in_uri is passed...
			 */
		} else if (!WidgetSignatureXMLParser_IsXMLSignatureNS(in_namespace_uri)
					&& !WidgetSignatureXMLParser_IsXMLSignaturePropertiesNS(in_namespace_uri)) {
			/* temporary support for JIL signature */
			return SLIM_SAXHNDL_E_PARSE;
		}
	} else {
		/*
		 * No namespace URI is specified.
		 * In this case, we treat it as an element belonging to the W3C xmldsig NS.
		 */
	}

	if (parser->fInSignedInfo) {
		result = TWidgetSignatureXMLParser_AppendCanonicalizedString(parser, token_info);
		if (result != SLIM_SAXHNDL_E_OK) {
			return result;
		}
	}

	if (parser->fState == SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_IGNORE_ELEMENTS) {
		return SLIM_SAXHNDL_E_OK;
	}

	info = WidgetSignatureXMLElementInfo_CaseFindSS(in_local_name->s, in_local_name->len);
	if (info == slim_nil) {
		if (parser->fState == SLIM_WIDGET_SIGNATURE_PARSER_STATE_NONE) {
			/*
			 * Invalid root element.
			 * No worth to continue parsing.
			 */
			return SLIM_SAXHNDL_E_PARSE;
		}
		goto unknown_element;
	}

	result = SLIM_SAXHNDL_E_OK;

	switch (parser->fState) {
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_NONE:
		switch (info->fBase.fID) {
		case SLIM_TKID_WSGTEL_Signature:
			if (parser->fFlag & SLIM_WIDGET_SIGNATURE_PARSER_FOUND_SIGNATURE) {
				goto unknown_element;
			}
			parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE;
			break;
		default:
			return SLIM_SAXHNDL_E_PARSE;
		}
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE:
		switch (info->fBase.fID) {
		case SLIM_TKID_WSGTEL_SignedInfo:
			if (parser->fFlag & SLIM_WIDGET_SIGNATURE_PARSER_FOUND_SIGNEDINFO) {
				goto unknown_element;
			}
			parser->fInSignedInfo = slim_true;
			result = TXMLWriter_StartDocumentwithcanonical(parser->fWriter);
			result = WidgetSignatureXMLParser_ConvertWriterRetcode(result);
			if (result != SLIM_SAXHNDL_E_OK) {
				break;
			}
			result = TWidgetSignatureXMLParser_AppendCanonicalizedString(parser, token_info);
			if (result != SLIM_SAXHNDL_E_OK) {
				break;
			}
			parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO;

			result = TWidgetSignatureXMLParser_HandleSignedInfoElement(parser, slim_true);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO;
			}
			break;
		case SLIM_TKID_WSGTEL_SignatureValue:
			if (parser->fFlag & SLIM_WIDGET_SIGNATURE_PARSER_FOUND_SIGNATUREVALUE) {
				goto unknown_element;
			}
			parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNATUREVALUE;
			break;
		case SLIM_TKID_WSGTEL_KeyInfo:
			if (parser->fFlag & SLIM_WIDGET_SIGNATURE_PARSER_FOUND_KEYINFO) {
				goto unknown_element;
			}
			parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_KEYINFO;
			break;
		default:
			goto unknown_element;
		}
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO:
		switch (info->fBase.fID) {
		case SLIM_TKID_WSGTEL_CanonicalizationMethod:
			if (parser->fFlag & SLIM_WIDGET_SIGNATURE_PARSER_FOUND_CANONICALIZATIONMETHOD) {
				goto unknown_element;
			}
			result = TWidgetSignatureXMLParser_HandleCanonicalizationMethodElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO_CANONICALIZATIONMETHOD;
			}
			break;
		case SLIM_TKID_WSGTEL_SignatureMethod:
			if (parser->fFlag & SLIM_WIDGET_SIGNATURE_PARSER_FOUND_SIGNATUREMETHOD) {
				goto unknown_element;
			}
			result = TWidgetSignatureXMLParser_HandleSignatureMethodElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO_SIGNATUREMETHOD;
			}
			break;
		case SLIM_TKID_WSGTEL_Reference:
			result = TWidgetSignatureXMLParser_HandleReferenceElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO_REFERENCE;
			}
			break;
		default:
			goto unknown_element;
		}
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO_REFERENCE:
		switch (info->fBase.fID) {
		case SLIM_TKID_WSGTEL_DigestMethod:
			if (parser->fReferenceFlag & SLIM_WIDGET_SIGNATURE_PARSER_FOUND_REFERENCE_DIGESTMETHOD) {
				goto unknown_element;
			}
			result = TWidgetSignatureXMLParser_HandleDigestMethodElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO_REFERENCE_DIGESTMETHOD;
			}
			break;
		case SLIM_TKID_WSGTEL_DigestValue:
			if (parser->fReferenceFlag & SLIM_WIDGET_SIGNATURE_PARSER_FOUND_REFERENCE_DIGESTVALUE) {
				goto unknown_element;
			}
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO_REFERENCE_DIGESTVALUE;
			}
			break;
		default:
			goto unknown_element;
		}
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_KEYINFO:
		switch (info->fBase.fID) {
		case SLIM_TKID_WSGTEL_X509Data:
			if (parser->fFlag & SLIM_WIDGET_SIGNATURE_PARSER_FOUND_X509DATA) {
				goto unknown_element;
			}
			parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_KEYINFO_X509DATA;
			break;
		default:
			goto unknown_element;
		}
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_KEYINFO_X509DATA:
		switch (info->fBase.fID) {
		case SLIM_TKID_WSGTEL_X509Certificate:
			parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_KEYINFO_X509DATA_X509CERTIFICATE;
			break;
		default:
			goto unknown_element;
		}
		break;
	default:
		goto unknown_element;
	}

	return result;

unknown_element:
	SLIM_ASSERT(parser->fUnknownSubRootPix == slim_pix_nil);
	parser->fPrevState = parser->fState;
	parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_IGNORE_ELEMENTS;
	parser->fUnknownSubRootPix = TWidgetSignatureXMLParser_CurrentElementPix(parser);
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
WidgetSignatureXMLContentHandler_EndElement(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname)

{
	TWidgetSignatureXMLParser *parser;
	TWidgetSignatureXMLElementInfo *info;
	slim_int result;
	TWidgetSignatureXMLParser_TokenInfo token_info;
	TWidgetSignatureXMLParser_TokenEndElement end_elem;

	result = SLIM_SAXHNDL_E_OK;

	parser = (TWidgetSignatureXMLParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	if (parser->fInSignedInfo) {
		token_info.fType = SLIM_WIDGET_SIGNATURE_PARSER_TOKEN_TYPE_ENDELEMENT;
		end_elem.fNamespaceURI = in_namespace_uri;
		end_elem.fLocalName = in_local_name;
		end_elem.fQName = in_qname;
		token_info.u.uEndElement = end_elem;
		result = TWidgetSignatureXMLParser_AppendCanonicalizedString(parser, token_info);
		if (result != SLIM_SAXHNDL_E_OK) {
			return result;
		}
	}

	if (parser->fState == SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_IGNORE_ELEMENTS) {
		if (TWidgetSignatureXMLParser_CurrentElementPix(parser) == parser->fUnknownSubRootPix) {
			parser->fState = parser->fPrevState;
			parser->fUnknownSubRootPix = slim_pix_nil;
		}
		return SLIM_SAXHNDL_E_OK;
	}

	info = WidgetSignatureXMLElementInfo_CaseFindSS(in_local_name->s, in_local_name->len);
	if (info == slim_nil) {
		return SLIM_SAXHNDL_E_PARSE;
	}

	switch (parser->fState) {
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE:
		parser->fFlag |= SLIM_WIDGET_SIGNATURE_PARSER_FOUND_SIGNATURE;
		parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_NONE;
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO:
		parser->fFlag |= SLIM_WIDGET_SIGNATURE_PARSER_FOUND_SIGNEDINFO;
		parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE;
		if (parser->fInSignedInfo) {
			result = TXMLWriter_EndDocument(parser->fWriter);
			result = WidgetSignatureXMLParser_ConvertWriterRetcode(result);
			parser->fInSignedInfo = slim_false;
		}
		result = TWidgetSignatureXMLParser_HandleSignedInfoElement(parser, slim_false);
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO_CANONICALIZATIONMETHOD:
		parser->fFlag |= SLIM_WIDGET_SIGNATURE_PARSER_FOUND_CANONICALIZATIONMETHOD;
		parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO;
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO_SIGNATUREMETHOD:
		parser->fFlag |= SLIM_WIDGET_SIGNATURE_PARSER_FOUND_SIGNATUREMETHOD;
		parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO;
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO_REFERENCE:
		if (!(parser->fReferenceFlag & SLIM_WIDGET_SIGNATURE_PARSER_FOUND_REFERENCE_DIGESTMETHOD) ||
			!(parser->fReferenceFlag & SLIM_WIDGET_SIGNATURE_PARSER_FOUND_REFERENCE_DIGESTVALUE)) {
			return SLIM_SAXHNDL_E_PARSE;
		}
		parser->fReferenceFlag &= ~SLIM_WIDGET_SIGNATURE_PARSER_FOUND_REFERENCE_DIGESTMETHOD;
		parser->fReferenceFlag &= ~SLIM_WIDGET_SIGNATURE_PARSER_FOUND_REFERENCE_DIGESTVALUE;
		parser->fFlag |= SLIM_WIDGET_SIGNATURE_PARSER_FOUND_REFERENCE;
		parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO;
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO_REFERENCE_DIGESTMETHOD:
		parser->fReferenceFlag |= SLIM_WIDGET_SIGNATURE_PARSER_FOUND_REFERENCE_DIGESTMETHOD;
		parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO_REFERENCE;
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO_REFERENCE_DIGESTVALUE:
		parser->fReferenceFlag |= SLIM_WIDGET_SIGNATURE_PARSER_FOUND_REFERENCE_DIGESTVALUE;
		parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO_REFERENCE;
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNATUREVALUE:
		parser->fFlag |= SLIM_WIDGET_SIGNATURE_PARSER_FOUND_SIGNATUREVALUE;
		parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE;
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_KEYINFO:
		parser->fFlag |= SLIM_WIDGET_SIGNATURE_PARSER_FOUND_KEYINFO;
		parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE;
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_KEYINFO_X509DATA:
		parser->fFlag |= SLIM_WIDGET_SIGNATURE_PARSER_FOUND_X509DATA;
		parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_KEYINFO;
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_KEYINFO_X509DATA_X509CERTIFICATE:
		parser->fFlag |= SLIM_WIDGET_SIGNATURE_PARSER_FOUND_X509CERTIFICATE;
		parser->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_KEYINFO_X509DATA;
		break;
	default:
		return SLIM_SAXHNDL_E_PARSE;
	}

	return result;
}

static slim_int
TWidgetSignatureXMLParser_DigestValueFromBase64(TWidgetSignatureXMLParser *self, slim_char *in_str, slim_int in_len)
{
	TWidgetSignatureReferenceXMLInfo *reference;
	slim_int decoded_size;
	slim_byte *decoded_byte;

	/* "Line breaks normalized to #xA on input, before parsing" from http://www.w3.org/TR/2001/REC-xml-c14n-20010315 */
	decoded_size = slim_base64_decode(in_str, in_len, slim_nil, 0, SLIM_T("\x0A"), slim_nil);
	if (decoded_size < 0) {
		return SLIM_SAXHNDL_E_PARSE;
	}
	decoded_byte = slim_memory_alloc(decoded_size * sizeof(slim_byte));
	if (decoded_byte == slim_nil) {
		return SLIM_SAXHNDL_E_NOMEM;
	}

	/* "Line breaks normalized to #xA on input, before parsing" from http://www.w3.org/TR/2001/REC-xml-c14n-20010315 */
	decoded_size = slim_base64_decode(in_str, in_len, decoded_byte, decoded_size, SLIM_T("\x0A"), slim_nil);

	if (decoded_size < 0) {
		slim_memory_free(decoded_byte);
		return SLIM_SAXHNDL_E_PARSE;
	}

	reference = slim_vhandle_lock(self->fSignatureXMLInfo->fReferenceList);
	reference += (self->fSignatureXMLInfo->fReferences - 1);
	reference->fDigestValue = decoded_byte;
	reference->fDigestValueLen = decoded_size;
	slim_vhandle_unlock(self->fSignatureXMLInfo->fReferenceList);

	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TWidgetSignatureXMLParser_SignatureValueFromBase64(TWidgetSignatureXMLParser *self, slim_char *in_str, slim_int in_len)
{
	slim_int decoded_size;
	slim_byte *decoded_byte;

	/* "Line breaks normalized to #xA on input, before parsing" from http://www.w3.org/TR/2001/REC-xml-c14n-20010315 */
	decoded_size = slim_base64_decode(in_str, in_len, slim_nil, 0, SLIM_T("\x0A"), slim_nil);
	if (decoded_size < 0) {
		return SLIM_SAXHNDL_E_PARSE;
	}
	decoded_byte = slim_memory_alloc(decoded_size * sizeof(slim_byte));
	if (decoded_byte == slim_nil) {
		return SLIM_SAXHNDL_E_NOMEM;
	}

	/* "Line breaks normalized to #xA on input, before parsing" from http://www.w3.org/TR/2001/REC-xml-c14n-20010315 */
	decoded_size = slim_base64_decode(in_str, in_len, decoded_byte, decoded_size, SLIM_T("\x0A"), slim_nil);

	if (decoded_size < 0) {
		slim_memory_free(decoded_byte);
		return SLIM_SAXHNDL_E_PARSE;
	}

	self->fSignatureXMLInfo->fSignatureValue = decoded_byte;
	self->fSignatureXMLInfo->fSignatureValueLen = decoded_size;

	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TWidgetSignatureXMLParser_MakeCertFromBase64(TWidgetSignatureXMLParser *self, slim_char *in_str, slim_int in_len)
{
	TCertList *cert_list;
	slim_int decoded_cert_size;
	slim_byte *cert_byte;
	slim_int ret;

	ret = SLIM_SAXHNDL_E_OK;

	/* "Line breaks normalized to #xA on input, before parsing" from http://www.w3.org/TR/2001/REC-xml-c14n-20010315 */
	decoded_cert_size = slim_base64_decode(in_str, in_len, slim_nil, 0, SLIM_T("\x0A"), slim_nil);

	if (decoded_cert_size < 0) {
		return SLIM_SAXHNDL_E_PARSE;
	}
	
	cert_byte = slim_memory_alloc(decoded_cert_size * sizeof(slim_byte));
	if (cert_byte == slim_nil) {
		return SLIM_SAXHNDL_E_NOMEM;
	}

	/* "Line breaks normalized to #xA on input, before parsing" from http://www.w3.org/TR/2001/REC-xml-c14n-20010315 */
	decoded_cert_size = slim_base64_decode(in_str, in_len, cert_byte, decoded_cert_size, SLIM_T("\x0A"), slim_nil);

	if (decoded_cert_size < 0) {
		ret = SLIM_SAXHNDL_E_PARSE;
		goto exit;
	}

	cert_list = &self->fSignatureXMLInfo->fCertList;
	if (*cert_list == slim_nil) {
		*cert_list = CertList_New(SLIM_CERTLIST_TYPE_SERVER);
		if (*cert_list == slim_nil) {
			ret = SLIM_SAXHNDL_E_PARSE;
			goto exit;
		}
	}
	if (TCertList_AppendSS(*cert_list, cert_byte, decoded_cert_size, 0) < 0) {
		ret = SLIM_SAXHNDL_E_PARSE;
		goto exit;
	}

exit:
	slim_memory_free(cert_byte);

	return ret;
}

/*
 * In following XML, there are multiple text node under the title element.
 *
 *   <title>title1<foobar />title2</title>
 *
 * We only use the first text.
 */
static slim_int
WidgetSignatureXMLContentHandler_Characters(TXMLContentHandler *in_handler, slim_char *in_str,
	slim_int in_off, slim_int in_len)
{
	TWidgetSignatureXMLParser *parser;
	slim_int ret;
	TWidgetSignatureXMLParser_TokenInfo token_info;
	TWidgetSignatureXMLParser_TokenCharacters characters;

	parser = (TWidgetSignatureXMLParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	in_str += in_off;

	ret = SLIM_SAXHNDL_E_OK;

	if (parser->fInSignedInfo) {
		token_info.fType = SLIM_WIDGET_SIGNATURE_PARSER_TOKEN_TYPE_CHARACTERS;
		SLIM_SPLIT_SS_SET(characters.fText, in_str, in_len);
		token_info.u.uCharacters = characters;
		ret = TWidgetSignatureXMLParser_AppendCanonicalizedString(parser, token_info);
		if (ret != SLIM_SAXHNDL_E_OK) {
			return ret;
		}
	}

	slim_ss_zapwhite(&in_str, &in_len);
	
	switch (parser->fState) {
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNEDINFO_REFERENCE_DIGESTVALUE:
		ret = TWidgetSignatureXMLParser_DigestValueFromBase64(parser, in_str, in_len);
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_SIGNATUREVALUE:
		ret = TWidgetSignatureXMLParser_SignatureValueFromBase64(parser, in_str, in_len);
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_STATE_SIGNATURE_KEYINFO_X509DATA_X509CERTIFICATE:
		ret = TWidgetSignatureXMLParser_MakeCertFromBase64(parser, in_str, in_len);
		break;
	default:
		/* ignore */
		break;
	}

	return ret;
}

static slim_int
WidgetSignatureXMLContentHandler_IgnorableWhitespace(TXMLContentHandler *in_handler, slim_char *in_str, 
	slim_int in_off, slim_int in_len)
{
	TWidgetSignatureXMLParser *parser;
	slim_int ret;
	TWidgetSignatureXMLParser_TokenInfo token_info;
	TWidgetSignatureXMLParser_TokenIgnorableWhiteSpace whitespace;

	parser = (TWidgetSignatureXMLParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	ret = SLIM_SAXHNDL_E_OK;

	if (parser->fInSignedInfo) {
		in_str += in_off;

		token_info.fType = SLIM_WIDGET_SIGNATURE_PARSER_TOKEN_TYPE_IGNORABLEWHITESPACE;
		SLIM_SPLIT_SS_SET(whitespace.fWhiteSpace, in_str, in_len);
		token_info.u.uIgnorableWhiteSpace = whitespace;
		ret = TWidgetSignatureXMLParser_AppendCanonicalizedString(parser, token_info);
	}
	return ret;
}

void
WidgetSignatureXMLParser_Initialize(TWidgetSignatureXMLParserClass *in_class)
{
	XMLTokenizer_Initialize(&in_class->fTokenizerClass);
	TextXMLReader_Initialize(&in_class->fReaderClass, &in_class->fTokenizerClass);
	XMLContentHandler_Initialize(&in_class->fContentHandlerClass);

	/* override methods */
	in_class->fContentHandlerClass.fStartElement = WidgetSignatureXMLContentHandler_StartElement;
	in_class->fContentHandlerClass.fEndElement = WidgetSignatureXMLContentHandler_EndElement;
	in_class->fContentHandlerClass.fCharacters = WidgetSignatureXMLContentHandler_Characters;
	in_class->fContentHandlerClass.fIgnorableWhitespace = WidgetSignatureXMLContentHandler_IgnorableWhitespace;
}

void
WidgetSignatureXMLParser_Finalize(TWidgetSignatureXMLParserClass *in_class)
{
	XMLContentHandler_Finalize(&in_class->fContentHandlerClass);
	TextXMLReader_Finalize(&in_class->fReaderClass);
	XMLTokenizer_Finalize(&in_class->fTokenizerClass);
}

/* TWidgetSignatureXMLParser */

slim_bool
TWidgetSignatureXMLParser_Initialize(TWidgetSignatureXMLParser *self, TWidgetSignatureXMLParserClass *in_class)
{
	slim_bool ok;

	SLIM_ASSERT(in_class != slim_nil);

	self->fClass = in_class;
	self->fState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_NONE;
	self->fFlag = SLIM_FLAG_NONE;
	self->fReferenceFlag = SLIM_FLAG_NONE;
	self->fUnknownSubRootPix = slim_pix_nil;
	self->fPrevState = SLIM_WIDGET_SIGNATURE_PARSER_STATE_NONE;
	self->fInSignedInfo = slim_false;
	self->fWriter = slim_nil;
	self->fSignedInfo = slim_nil;

	self->fEmptyNSURI = FixedString_NewCS(SLIM_T(""));
	if (self->fEmptyNSURI == slim_nil) {
		return slim_false;
	}

	ok = TTextXMLReader_Init(&self->fReader, &in_class->fReaderClass, (slim_opaque)self);
	if (!ok) {
		TFixedString_Delete(self->fEmptyNSURI);
		return slim_false;
	}

	TXMLContentHandler_Init(&self->fContentHandler, &in_class->fContentHandlerClass, (slim_opaque)self);
	TXMLReader_SetContentHandler(&self->fReader.fBase, &self->fContentHandler);

	return slim_true;
}

void
TWidgetSignatureXMLParser_Finalize(TWidgetSignatureXMLParser *self)
{
	TXMLReader_Tidy(&self->fReader.fBase);
	TXMLContentHandler_Tidy(&self->fContentHandler);
	TFixedString_Delete(self->fEmptyNSURI);
	TXMLWriter_Delete(self->fWriter);
}


static slim_int
TWidgetSignatureXMLParser_CheckSignatureParser(TWidgetSignatureXMLParser *self)
{
	SLIM_ASSERT(self != slim_nil);
	if (self == slim_nil) {
		return SLIM_E_INVAL;
	}

	if ((self->fFlag & SLIM_WIDGET_SIGNATURE_PARSER_FOUNDMASK) != SLIM_WIDGET_SIGNATURE_PARSER_FOUNDMASK) {
		return SLIM_E_INVAL;
	}

	return SLIM_E_OK;
}

slim_int
TWidgetSignatureXMLParser_Parse(TWidgetSignatureXMLParser *self, slim_char *in_str, slim_int in_len,
	slim_int in_charset, TWidgetSignatureXMLInfo *out_info)
{
	slim_char *buf;
	slim_int result, len, type, num;
	TXMLReaderInput input;

	SLIM_ASSERT(in_str != slim_nil && in_len > 0 && out_info != slim_nil);

	buf = in_str;
	len = in_len;

	/* check BOM */
	num = SLIM_ABS(slim_i18n_checkch_ucs_utf8(buf, len, &type));
	if (type == SLIM_I18NCHAR_TYPE_UCS_UTF8_BOM) {
		/* skip BOM */
		buf = buf + num;
		len = len - num;
	}

	TXMLReaderInput_Initialize(&input, buf, len, in_charset, slim_true);
	self->fSignatureXMLInfo = out_info;

	self->fWriter = XMLWriter_New(SLIM_CHARSET_UTF_8,out_info->fCanonicalizedString);
	if (self->fWriter == slim_nil) {
		self->fSignatureXMLInfo = slim_nil;
		TXMLReaderInput_Finalize(&input);
		return SLIM_E_NOMEM;
	}
	result = TXMLReader_Parse(&self->fReader.fBase, &input, -1);

	switch (result) {
	case SLIM_XMLREADER_E_OK:
	case SLIM_XMLREADER_E_EOF:
		result = TWidgetSignatureXMLParser_CheckSignatureParser(self);
		break;
	case SLIM_XMLREADER_E_NOMEM:
		result = SLIM_E_NOMEM;
		break;
	case SLIM_XMLREADER_E_PARSE:
		result = SLIM_E_INVAL;
		break;
	default:
		result = SLIM_E_GENERIC;
		break;
	}

	self->fSignatureXMLInfo = slim_nil;
	TXMLReaderInput_Finalize(&input);

	return result;
}
#endif /* SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE */
