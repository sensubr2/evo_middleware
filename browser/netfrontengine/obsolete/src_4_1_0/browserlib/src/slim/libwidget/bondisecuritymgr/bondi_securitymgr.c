/*
	bondi_securitymgr.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  bondi_securitymgr.c
 */

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
#include <slim/widget/bondisecuritymgr/bondisecuritymgr.h>
#include <slim/private/widget/bondisecuritymgr/bondisecuritymgr.h>

enum {
	SLIM_BONDIPOLICY_GLOBMATCHSTATE_NONE = 0,
	SLIM_BONDIPOLICY_GLOBMATCHSTATE_ESCAPED,
	SLIM_BONDIPOLICY_GLOBMATCHSTATE_PREVBRACKET,
	SLIM_BONDIPOLICY_GLOBMATCHSTATE_CLASS,
	SLIM_BONDIPOLICY_GLOBMATCHSTATE_ESCAPEDCLASS
};

/* TBONDISecurityManager */

/*
 * in_user_data is application data.
 * used in prompt callback function.
 */
TBONDISecurityManager
BONDISecurityManager_New(slim_opaque in_user_data)
{
	TBONDISecurityManager self;
	iTBONDISecurityManager *iself;
	TFixedString *fix_str;
	slim_int result;
	slim_bool ok;

	self = (TBONDISecurityManager)slim_handle_zeroalloc(sizeof(iTBONDISecurityManager));
	if (self == slim_nil) {
		return slim_nil;
	}

	iself = TBONDISecurityManager_Lock(self);

	iself->fDeviceCapHTTP = slim_handle_alloc(sizeof(TFixedString));
	if (iself->fDeviceCapHTTP == slim_nil) {
		goto error_0;
	}
	fix_str = slim_handle_lock(iself->fDeviceCapHTTP);
	(*fix_str) = FixedString_NewCS(SLIM_BONDIPOLICY_DEVICECAP_HTTP);
	if (*fix_str == slim_nil) {
		slim_handle_unlock(iself->fDeviceCapHTTP);
		goto error_0;
	}
	slim_handle_unlock(iself->fDeviceCapHTTP);

	iself->fDeviceCapHTTPS = slim_handle_alloc(sizeof(TFixedString));
	if (iself->fDeviceCapHTTPS == slim_nil) {
		goto error_0;
	}
	fix_str = slim_handle_lock(iself->fDeviceCapHTTPS);
	(*fix_str) = FixedString_NewCS(SLIM_BONDIPOLICY_DEVICECAP_HTTPS);
	if (*fix_str == slim_nil) {
		slim_handle_unlock(iself->fDeviceCapHTTPS);
		goto error_0;
	}
	slim_handle_unlock(iself->fDeviceCapHTTPS);

	result = TBONDIPolicyParser_Initialize(&iself->fPolicyParser);
	if (result != SLIM_E_OK) {
		goto error_0;
	}

	ok = RegExp_Initialize(&iself->fRegExpClass);
	if (!ok) {
		goto error_1;
	}

	iself->fUserData = in_user_data;

	iself->fCertStorage = BONDICertStorage_New();
	if (iself->fCertStorage == slim_nil) {
		goto error_2;
	}

	TBONDISecurityManager_Unlock(self);

	return self;

error_2:
	RegExp_Finalize(&iself->fRegExpClass);
error_1:
	TBONDIPolicyParser_Finalize(&iself->fPolicyParser);
error_0:
	if (iself->fDeviceCapHTTP != slim_nil) {
		fix_str = slim_handle_lock(iself->fDeviceCapHTTP);
		if (*fix_str != slim_nil) {
			TFixedString_Delete(*fix_str);
		}
		slim_handle_unlock(iself->fDeviceCapHTTP);
		slim_handle_free(iself->fDeviceCapHTTP);
	}
	if (iself->fDeviceCapHTTPS != slim_nil) {
		fix_str = slim_handle_lock(iself->fDeviceCapHTTPS);
		if (*fix_str != slim_nil) {
			TFixedString_Delete(*fix_str);
		}
		slim_handle_unlock(iself->fDeviceCapHTTPS);
		slim_handle_free(iself->fDeviceCapHTTPS);
	}
	TBONDISecurityManager_Unlock(self);
	slim_handle_free((slim_handle)self);

	return slim_nil;
}

static slim_int
TBONDISecurityManager_Verify(TBONDISecurityManager self, TBONDIPolicyParser *in_parser)
{
	iTBONDISecurityManager *iself;
	TBONDIVerifier verifier; 
	TWidgetSignatureXMLInfo *sigxmlinfo;
	TCert *signer;
	TWidgetSignatureReferenceXMLInfo ref;
	slim_split_ss referenced_ss;
	slim_int ret, i, validated_index = 0;
	slim_time time;
	slim_bool *reference_validated;

	SLIM_ASSERT(self != slim_nil);

	iself = TBONDISecurityManager_Lock(self);
	sigxmlinfo = &in_parser->fSignatureInfo;

	ret = TWidgetSignatureXMLInfo_CheckSignatureInfo(sigxmlinfo);
	if (ret != SLIM_E_OK) {
		ret = SLIM_BONDI_E_VERIFY_XML_SIGNATURE;
		goto exit;
	}

	/* Signature validation #1 -- Verify certificate chain. */
	verifier = BONDIVerifier_New(iself->fCertStorage);
	if (verifier == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit;
	}
	ret = TBONDIVerifier_SetCertList(verifier, sigxmlinfo->fCertList);
	if (ret == SLIM_E_OK) {
		ret = TBONDIVerifier_EnableExpireCheck(verifier, slim_true);
		if (ret == SLIM_E_OK) {
			ret = TBONDIVerifier_Certify(verifier, slim_time_currenttime(&time) ? &time : slim_nil);
		}
	}

	TBONDIVerifier_Delete(verifier);
	if (ret != SLIM_E_OK) {
		ret = SLIM_BONDI_E_VERIFY_XML_SIGNATURE;
		goto exit;
	}

	/* Signature validation #2 -- Verify signature. */
	ret = TCertList_BeginDecodeFirst(sigxmlinfo->fCertList, &signer);
	if (ret != SLIM_CERT_E_OK) {
		ret = SLIM_BONDI_E_VERIFY_XML_SIGNATURE;
		goto exit;
	}

#if 0
	/* todo:
	   NFW3.0 is not supported canonicalization xml.
	   When we were supporting SBM/JIL, canonical xml was supported partly.
	   In NFW 3.1, digsig of content supports cannonicalization xml.
	   But bondi policy xml is not supported. */
	TXMLWStringOutput_LockString(sigxmlinfo->fCanonicalizedString, &canonicalized_string, &canonicalized_string_len);
	ret = TRSAPublicKey_Verify(&signer->fPublicKey, SLIM_CRYPT_SIGN_ALGO_SHA1_RSA_SIGN,
							   (slim_byte *)canonicalized_string, canonicalized_string_len,
							   (slim_byte *)sigxmlinfo->fSignatureValue, sigxmlinfo->fSignatureValueLen);
	TXMLWStringOutput_UnlockString(sigxmlinfo->fCanonicalizedString);
#else
	ret = TRSAPublicKey_Verify(&signer->fPublicKey, SLIM_CRYPT_SIGN_ALGO_SHA1_RSA_SIGN,
							   (slim_byte *)sigxmlinfo->fSignedInfo, sigxmlinfo->fSignedInfoLen,
							   (slim_byte *)sigxmlinfo->fSignatureValue, sigxmlinfo->fSignatureValueLen);
#endif

	TCertList_EndDecode(sigxmlinfo->fCertList, signer);
	if (ret != SLIM_E_OK) {
		ret = SLIM_BONDI_E_VERIFY_XML_SIGNATURE;
		goto exit;
	}

	/* Reference validation. */
	if (in_parser->fSignedPolicies != sigxmlinfo->fReferences) {
		ret = SLIM_BONDI_E_VERIFY_XML_SIGNATURE;
		goto exit;
	}
	reference_validated = (slim_bool*)slim_memory_alloc(in_parser->fSignedPolicies * sizeof(slim_bool));
	if (reference_validated == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit;
	}
	for (i = 0; i < in_parser->fSignedPolicies; i++) {
		reference_validated[i] = slim_false;
	}

	for (i = 0; i < sigxmlinfo->fReferences; i++) {
		ret = TWidgetSignatureXMLInfo_GetReferenceXMLInfo(sigxmlinfo, i, &ref);
		if (ret == SLIM_E_OK) {
			ret = TBONDIPolicyParser_GetPolicyBaseSS(in_parser, ref.fURI, &referenced_ss, &validated_index);
			if (ret == SLIM_E_OK) {
				ret = TWidgetSignatureRefernceXMLInfo_CheckDigest(&ref, referenced_ss.s, referenced_ss.len);
			}
		}
		if (ret != SLIM_E_OK || reference_validated[validated_index]) {
			ret = SLIM_BONDI_E_VERIFY_XML_SIGNATURE;
			goto exit_1;
		}
		reference_validated[validated_index] = slim_true;
	}
	ret = SLIM_E_OK;

exit_1:
	slim_memory_free(reference_validated);
exit:
	TBONDISecurityManager_Unlock(self);

	return ret;
}

slim_int
TBONDISecurityManager_ApplyPolicyXML(TBONDISecurityManager self, slim_char *in_xml, slim_int in_len)
{
	iTBONDISecurityManager *iself;
	TBONDIPolicyParser *parser;
	slim_int result;

	iself = TBONDISecurityManager_Lock(self);

	parser = &iself->fPolicyParser;
	SLIM_ASSERT(parser != slim_nil);

	result = TBONDIPolicyParser_ApplyPolicyXML(parser, in_xml, in_len);
	if (result == SLIM_E_OK && 0 < parser->fSignatureSS.len) {
		result = TBONDISecurityManager_Verify(self, parser);
	}

	TBONDISecurityManager_Unlock(self);

	return result;
}

void
TBONDISecurityManager_SetPromptSecurityCallback(TBONDISecurityManager self, BONDISecurityManager_PromptProc in_func)
{
	iTBONDISecurityManager *iself;

	iself = TBONDISecurityManager_Locate(self);
	iself->fPromptProc = in_func;
	TBONDISecurityManager_Unlocate(self);
}

slim_int
TBONDISecurityManager_ImportCert(TBONDISecurityManager self, TCertListImportInfo *in_info)
{
	iTBONDISecurityManager *iself;
	slim_int result;

	iself = TBONDISecurityManager_Lock(self);
	result = TBONDICertStorage_ImportCert(iself->fCertStorage, in_info);
	TBONDISecurityManager_Unlock(self);

	return result;
}

slim_int
TBONDISecurityManager_ImportCertForContents(TBONDISecurityManager self, TCertListImportInfo *in_info)
{
	iTBONDISecurityManager *iself;
	slim_int result;

	iself = TBONDISecurityManager_Lock(self);
	result = TBONDICertStorage_ImportCertForContents(iself->fCertStorage, in_info);
	TBONDISecurityManager_Unlock(self);

	return result;
}

void
TBONDISecurityManager_Delete(TBONDISecurityManager self)
{
	iTBONDISecurityManager *iself;
	TFixedString *fix_str;

	iself = TBONDISecurityManager_Locate(self);

	TBONDICertStorage_Delete(iself->fCertStorage);

	RegExp_Finalize(&iself->fRegExpClass);
	TBONDIPolicyParser_Finalize(&iself->fPolicyParser);

	fix_str = slim_handle_lock(iself->fDeviceCapHTTP);
	TFixedString_Delete(*fix_str);
	slim_handle_unlock(iself->fDeviceCapHTTP);
	slim_handle_free(iself->fDeviceCapHTTP);
	
	fix_str = slim_handle_lock(iself->fDeviceCapHTTPS);
	TFixedString_Delete(*fix_str);
	slim_handle_unlock(iself->fDeviceCapHTTPS);
	slim_handle_free(iself->fDeviceCapHTTPS);

	TBONDISecurityManager_Unlocate(self);

	slim_handle_free((slim_handle)self);
}

slim_int
TBONDISecurityManager_GetDERCertNum(TBONDISecurityManager self)
{
	iTBONDISecurityManager *iself;
	slim_int result;

	iself = TBONDISecurityManager_Lock(self);
	result = TBONDICertStorage_GetDERCertNum(iself->fCertStorage);
	TBONDISecurityManager_Unlock(self);

	return result;
}

slim_int
TBONDISecurityManager_GetDERCert(TBONDISecurityManager self, slim_int in_domain_id, TBONDIDERCert *out_cert)
{
	iTBONDISecurityManager *iself;
	slim_int result;

	iself = TBONDISecurityManager_Lock(self);
	result = TBONDICertStorage_GetDERCert(iself->fCertStorage, in_domain_id, out_cert);
	TBONDISecurityManager_Unlock(self);

	return result;
}

slim_int
TBONDISecurityManager_RootCN(TBONDISecurityManager self, slim_int in_domain_id, TString *out_str)
{
	iTBONDISecurityManager *iself;
	slim_int ret;
	slim_byte *cert, *substr;
	slim_int len;
	TCert *subject;
	TBONDIDERCert der_cert;
	iTBONDIDERCert *ider_cert;

	iself = TBONDISecurityManager_Lock(self);

	ret = TBONDICertStorage_GetDERCert(iself->fCertStorage, in_domain_id, &der_cert);
	if (ret != SLIM_E_OK) {
		ret = SLIM_E_GENERIC;
		goto exit;
	}
	SLIM_ASSERT(der_cert != slim_nil);

	subject = Cert_New();
	if (subject == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit;
	}
	ider_cert = TBONDIDERCert_Lock(der_cert);
	cert = (slim_byte*)slim_handle_lock(ider_cert->fDERCert);
	len = ider_cert->fDERCertLen;
	ret = TCert_Decode(subject, cert, len);
	if (ret != SLIM_CERT_E_OK) {
		ret = SLIM_E_GENERIC;
		goto exit_cert;
	}
	if (TCert_BeginPeekSubjectRDN(subject, SLIM_CERT_NAME_CN)) {
		len = TCert_PeekSubjectRDN(subject, &substr);
		if (0 < len) {
			*out_str = String_NewSS(substr, len);
		}
		TCert_EndPeekSubjectRDN(subject);
		ret = SLIM_E_OK;
	} else {
		ret = SLIM_E_GENERIC;
	}

exit_cert:
	slim_handle_unlock(ider_cert->fDERCert);
	TBONDIDERCert_Unlock(der_cert);
	TCert_Delete(subject);
exit:
	TBONDISecurityManager_Unlock(self);

	return ret;
}

void
TBONDISecurityManager_PromptProc(TBONDISecurityManager self, TBONDISecurityExecution in_execution, TBONDISecurityPromptInfo *in_info)
{
	iTBONDISecurityManager *iself;

	iself = TBONDISecurityManager_Lock(self);
	iself->fPromptProc(iself->fUserData, in_execution, in_info);
	TBONDISecurityManager_Unlock(self);
}

/**
 * Regular Expression Matching function
 *
 * @param[in]  self          TBONDISecurityManager instance
 * @param[in]  in_str        xxx_match attr string
 * @param[in]  in_s          Attribute string
 * @param[in]  in_len        in_s length
 *
 * @retval  SLIM_E_OK        Match
 * @retval  SLIM_E_NOTFOUND  Nomatch
 * @retval  SLIM_E_NOMEM     Insufficient memory
 * @retval  SLIM_E_GENERIC   Other error
 */
static slim_int
TBONDISecurityManager_RegExpMatch(TBONDISecurityManager self, TString in_str, slim_char *in_s, slim_int in_len)
{
	iTBONDISecurityManager *iself;
	TRegExp reg_exp;
	TRegExpResult regexp_result;
	slim_char *p_s;
	slim_int p_l, err, result, i, head_i;
	slim_bool ok;

	SLIM_ASSERT(in_str != slim_nil);

	if (TString_Length(in_str) <= 0 || in_s == slim_nil || in_len <= 0) {
		return SLIM_E_NOTFOUND;
	}

	p_l = TString_Length(in_str);

	iself = TBONDISecurityManager_Lock(self);

	p_s = TString_Lock(in_str);
	reg_exp = RegExp_NewSS(&iself->fRegExpClass, p_s, p_l, SLIM_CHARSET_UTF_8, -1, slim_nil, slim_nil, &err);
	if (reg_exp == slim_nil) {
		result = (err == SLIM_REGEXP_ERR_PARSE) ? SLIM_E_GENERIC : SLIM_E_NOMEM;
		TString_Unlock(in_str);
		goto exit_0;
	}

	TRegExp_SetFlag(&iself->fRegExpClass, reg_exp, SLIM_REGEXP_FLAG_NORMAL);
	TString_Unlock(in_str);

	ok = TRegExpResult_Initialize(&regexp_result, &iself->fRegExpClass, reg_exp);
	if (!ok) {
		result = SLIM_E_NOMEM;
		goto exit_1;
	}

	head_i = TRegExp_MatchExec(&iself->fRegExpClass, reg_exp, in_s, in_len, &i, SLIM_CHARSET_UTF_8, &regexp_result);
	if (head_i < 0) {
		result = head_i;
	} else {
		result = SLIM_E_OK;
	}

	TRegExpResult_Finalize(&regexp_result);
exit_1:
	TRegExp_Delete(&iself->fRegExpClass, reg_exp);
exit_0:
	TBONDISecurityManager_Unlock(self);

	return result;
}

/**
 * Glob Matching function
 *
 * @param[in]  self          TBONDISecurityManager instance
 * @param[in]  in_str        xxx_match attr string
 * @param[in]  in_s          Attribute string
 * @param[in]  in_len        in_s length
 *
 * @retval  SLIM_E_OK        Match
 * @retval  SLIM_E_NOTFOUND  Nomatch
 * @retval  SLIM_E_NOMEM     Insufficient memory
 * @retval  SLIM_E_GENERIC   Other error
 */
static slim_int
TBONDISecurityManager_GlobMatch(TBONDISecurityManager self, TString in_str, slim_char *in_s, slim_int in_len)
{
	slim_int ret;
	slim_bool ok;
	slim_char *s;
	TString converted_str;
	TStringFormatCookie cookie;
	slim_int len, i;
	slim_int match_state;

	match_state = SLIM_BONDIPOLICY_GLOBMATCHSTATE_NONE;

	converted_str = String_NewSS(slim_nil, 0);
	if (converted_str == slim_nil) {
		return SLIM_E_NOMEM;
	}
	TString_StartFormat(converted_str, &cookie);
	len = TString_Length(in_str);
	s = TString_Lock(in_str);

	for (i = 0; i < len; i++, s++) {
		switch (match_state) {
		case SLIM_BONDIPOLICY_GLOBMATCHSTATE_NONE:
			switch (*s) {
			case SLIM_C('\\'):
				match_state = SLIM_BONDIPOLICY_GLOBMATCHSTATE_ESCAPED;
				break;
			case SLIM_C('*'):
				ok = TString_FormatCS(converted_str, &cookie, SLIM_T(".*"));
				if (!ok) {
					ret = SLIM_E_NOMEM;
					goto exit;
				}
				break;
			case SLIM_C('?'):
				ok = TString_FormatCS(converted_str, &cookie, SLIM_T("."));
				if (!ok) {
					ret = SLIM_E_NOMEM;
					goto exit;
				}
				break;
			case SLIM_C('['):
				ok = TString_FormatChar(converted_str, &cookie, SLIM_C('['));
				if (!ok) {
					ret = SLIM_E_NOMEM;
					goto exit;
				}
				match_state = SLIM_BONDIPOLICY_GLOBMATCHSTATE_PREVBRACKET;
				break;
			case SLIM_C('^'):
			case SLIM_C('$'):
			case SLIM_C('.'):
			case SLIM_C('+'):
			case SLIM_C('('):
			case SLIM_C(')'):
			case SLIM_C('{'):
			case SLIM_C('}'):
			case SLIM_C('|'):
				ok = TString_FormatChar(converted_str, &cookie, SLIM_C('\\'));
				if (!ok) {
					ret = SLIM_E_NOMEM;
					goto exit;
				}
				/* fall through */
			default:
				ok = TString_FormatChar(converted_str, &cookie, *s);
				if (!ok) {
					ret = SLIM_E_NOMEM;
					goto exit;
				}
				break;
			}
			break;
		case SLIM_BONDIPOLICY_GLOBMATCHSTATE_ESCAPED:
			switch (*s) {
			case SLIM_C('!'):
			case SLIM_C('^'):
			case SLIM_C('$'):
			case SLIM_C('\\'):
			case SLIM_C('.'):
			case SLIM_C('*'):
			case SLIM_C('+'):
			case SLIM_C('?'):
			case SLIM_C('('):
			case SLIM_C(')'):
			case SLIM_C('['):
			case SLIM_C(']'):
			case SLIM_C('{'):
			case SLIM_C('}'):
			case SLIM_C('|'):
				ok = TString_FormatChar(converted_str, &cookie, SLIM_C('\\'));
				if (!ok) {
					ret = SLIM_E_NOMEM;
					goto exit;
				}
				/* fall through */
			default:
				ok = TString_FormatChar(converted_str, &cookie, *s);
				if (!ok) {
					ret = SLIM_E_NOMEM;
					goto exit;
				}
				break;
			}
			match_state = SLIM_BONDIPOLICY_GLOBMATCHSTATE_NONE;
			break;
		case SLIM_BONDIPOLICY_GLOBMATCHSTATE_PREVBRACKET:
			switch (*s) {
			case SLIM_C('!'):
				ok = TString_FormatChar(converted_str, &cookie, SLIM_C('^'));
				if (!ok) {
					ret = SLIM_E_NOMEM;
					goto exit;
				}
				match_state = SLIM_BONDIPOLICY_GLOBMATCHSTATE_CLASS;
				break;
			case SLIM_C('^'):
				ok = TString_FormatCS(converted_str, &cookie, SLIM_T("\\^"));
				if (!ok) {
					ret = SLIM_E_NOMEM;
					goto exit;
				}
				match_state = SLIM_BONDIPOLICY_GLOBMATCHSTATE_CLASS;
				break;
			case SLIM_C('\\'):
				match_state = SLIM_BONDIPOLICY_GLOBMATCHSTATE_ESCAPEDCLASS;
				break;
			default:
				ok = TString_FormatChar(converted_str, &cookie, *s);
				if (!ok) {
					ret = SLIM_E_NOMEM;
					goto exit;
				}
				match_state = SLIM_BONDIPOLICY_GLOBMATCHSTATE_CLASS;
				break;
			}
			break;
		case SLIM_BONDIPOLICY_GLOBMATCHSTATE_CLASS:
			switch (*s) {
			case SLIM_C('\\'):
				match_state = SLIM_BONDIPOLICY_GLOBMATCHSTATE_ESCAPEDCLASS;
				break;
			case SLIM_C(']'):
				ok = TString_FormatChar(converted_str, &cookie, SLIM_C(']'));
				if (!ok) {
					ret = SLIM_E_NOMEM;
					goto exit;
				}
				match_state = SLIM_BONDIPOLICY_GLOBMATCHSTATE_NONE;
				break;
			default:
				ok = TString_FormatChar(converted_str, &cookie, *s);
				if (!ok) {
					ret = SLIM_E_NOMEM;
					goto exit;
				}
				break;
			}
			break;
		case SLIM_BONDIPOLICY_GLOBMATCHSTATE_ESCAPEDCLASS:
			switch (*s) {
			case SLIM_C('!'):
			case SLIM_C('^'):
			case SLIM_C('$'):
			case SLIM_C('\\'):
			case SLIM_C('.'):
			case SLIM_C('*'):
			case SLIM_C('+'):
			case SLIM_C('?'):
			case SLIM_C('('):
			case SLIM_C(')'):
			case SLIM_C('['):
			case SLIM_C(']'):
			case SLIM_C('{'):
			case SLIM_C('}'):
			case SLIM_C('|'):
				ok = TString_FormatChar(converted_str, &cookie, SLIM_C('\\'));
				if (!ok) {
					ret = SLIM_E_NOMEM;
					goto exit;
				}
				/* fall through */
			default:
				ok = TString_FormatChar(converted_str, &cookie, *s);
				if (!ok) {
					ret = SLIM_E_NOMEM;
					goto exit;
				}
				break;
			}
			match_state = SLIM_BONDIPOLICY_GLOBMATCHSTATE_CLASS;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	TString_Unlock(in_str);
	TString_EndFormat(converted_str, &cookie);

	ret = TBONDISecurityManager_RegExpMatch(self, converted_str, in_s, in_len);
	TString_Delete(converted_str);

	return ret;

exit:
	TString_Unlock(in_str);
	TString_EndFormat(converted_str, &cookie);
	TString_Delete(converted_str);

	return ret;
}

/**
 * Matching function
 *
 * @param[in]  self          TBONDISecurityManager instance
 * @param[in]  in_str        xxx_match attr string
 * @param[in]  in_s          Attribute string
 * @param[in]  in_len        in_s length
 * @param[in]  in_type       Matching type, equal or glob, RegExp
 *
 * @retval  SLIM_E_OK        Match
 * @retval  SLIM_E_NOTFOUND  Nomatch
 * @retval  SLIM_E_NOMEM     Insufficient memory
 * @retval  SLIM_E_GENERIC   Other error
 */
slim_int
TBONDISecurityManager_Match(TBONDISecurityManager self, TString in_str, slim_char *in_s, slim_int in_len, slim_int in_type)
{
	slim_bool equal;

	equal = slim_false;
	switch(in_type) { /* todo: use matching type enum */
	case SLIM_BONDIPOLICY_MATCHATTR_FUNC_EQUAL: /* string equality matching */
		if (TString_Length(in_str) <= 0 || in_s == slim_nil || in_len <= 0) {
			break;
		}
		equal = TString_EqualSS(in_str, in_s, in_len);
		break;
	case SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB: /* globbing matching */
		return TBONDISecurityManager_GlobMatch(self, in_str, in_s, in_len);
	case SLIM_BONDIPOLICY_MATCHATTR_FUNC_REGEXP: /* RegExp matching */
		return TBONDISecurityManager_RegExpMatch(self, in_str, in_s, in_len);
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	return equal ? SLIM_E_OK : SLIM_E_NOTFOUND;
}

/* TBONDISecurityExecution */

TBONDISecurityExecution 
BONDISecurityExecution_New(TBONDISecurityManager in_manager, slim_opaque in_user_data)
{
	TBONDISecurityExecution self;
	iTBONDISecurityExecution *iself;
	slim_int result;

	self = (TBONDISecurityExecution)slim_handle_zeroalloc(sizeof(iTBONDISecurityExecution));
	if (self == slim_nil) {
		return slim_nil;
	}

	iself = TBONDISecurityExecution_Lock(self);
	result = TBONDISecurityDecision_Initialize(&iself->fPDP, in_manager, self, in_user_data);
	TBONDISecurityExecution_Unlock(self);

	if (result != SLIM_E_OK) {
		slim_handle_free((slim_handle)self);
		return slim_nil;
	}

	return self;
}

void
TBONDISecurityExecution_SetSubjectAttributeCallback(TBONDISecurityExecution self, BONDISecurityInformation_GetSubjectAttributeProc in_get_func,
													BONDISecurityInformation_FinalizeSubjectAttributeProc in_finalize_func)
{
	iTBONDISecurityExecution *iself;

	iself = TBONDISecurityExecution_Locate(self);
	TBONDISecurityInformation_SetSubjectAttributeCallback(&iself->fPDP.fPIP, in_get_func, in_finalize_func);
	TBONDISecurityExecution_Unlocate(self);
}

slim_int
TBONDISecurityExecution_CheckPolicy(TBONDISecurityExecution self, slim_char *in_feature, slim_opaque in_jscustom_manager,
				slim_pix in_method_pix, slim_opaque in_argv, slim_int in_argc, slim_int *out_result)
{
	iTBONDISecurityExecution *iself;
	slim_int result;

	iself = TBONDISecurityExecution_Lock(self);
	result = TBONDISecurityDecision_CheckPolicy(&iself->fPDP, in_feature, in_jscustom_manager,
												in_method_pix, in_argv, in_argc, out_result);
	TBONDISecurityExecution_Unlock(self);

	return result;
}

void
TBONDISecurityExecution_Delete(TBONDISecurityExecution self)
{
	iTBONDISecurityExecution *iself;

	iself = TBONDISecurityExecution_Locate(self);
	TBONDISecurityDecision_Finalize(&iself->fPDP);
	TBONDISecurityExecution_Unlocate(self);

	slim_handle_free((slim_handle)self);
}

void
TBONDISecurityExecution_ReplyPrompt(TBONDISecurityExecution self, slim_int in_result)
{
	iTBONDISecurityExecution *iself;

	iself = TBONDISecurityExecution_Lock(self);
	TBONDISecurityDecision_ReplyPrompt(&iself->fPDP, in_result);
	TBONDISecurityExecution_Unlock(self);
}

slim_int
TBONDISecurityExecution_PromptResult(TBONDISecurityExecution self)
{
	iTBONDISecurityExecution *iself;
	slim_int ret;

	iself = TBONDISecurityExecution_Lock(self);
	ret = iself->fPDP.fPromptResult;
	TBONDISecurityExecution_Unlock(self);
	return ret;
}

void
TBONDISecurityExecution_SetPromptResult(TBONDISecurityExecution self, slim_int in_prompt_result)
{
	iTBONDISecurityExecution *iself;

	iself = TBONDISecurityExecution_Lock(self);
	iself->fPDP.fPromptResult = in_prompt_result;
	TBONDISecurityExecution_Unlock(self);
}


slim_int
TBONDISecurityExecution_IsPromptStorageChanged(TBONDISecurityExecution self, slim_bool* out_changed)
{
	iTBONDISecurityExecution *iself;
	slim_int ret;

	iself = TBONDISecurityExecution_Lock(self);
	ret = TBONDISecurityDecision_IsPromptStorageChanged(&iself->fPDP, out_changed);
	TBONDISecurityExecution_Unlock(self);

	return ret;
}

slim_int
TBONDISecurityExecution_SerializedPromptStorageSize(TBONDISecurityExecution self, slim_int* out_size)
{
	iTBONDISecurityExecution *iself;
	slim_int ret;

	iself = TBONDISecurityExecution_Lock(self);
	ret = TBONDISecurityDecision_SerializedPromptStorageSize(&iself->fPDP, out_size);
	TBONDISecurityExecution_Unlock(self);

	return ret;
}

slim_int
TBONDISecurityExecution_SerializePromptStorage(TBONDISecurityExecution self, TBONDIPromptStorageCookie *inout_cookie, slim_char *out_buf, slim_int in_len, slim_int *out_len)
{
	iTBONDISecurityExecution *iself;
	slim_int ret;

	iself = TBONDISecurityExecution_Lock(self);
	ret = TBONDISecurityDecision_SerializePromptStorage(&iself->fPDP, inout_cookie, out_buf, in_len, out_len);
	TBONDISecurityExecution_Unlock(self);

	return ret;
}

slim_int
TBONDISecurityExecution_DeserializePromptStorage(TBONDISecurityExecution self, TBONDIPromptStorageCookie *inout_cookie, slim_char *in_buf, slim_int in_len, slim_int *out_len)
{
	iTBONDISecurityExecution *iself;
	slim_int ret;

	iself = TBONDISecurityExecution_Lock(self);
	ret = TBONDISecurityDecision_DeserializePromptStorage(&iself->fPDP, inout_cookie, in_buf, in_len, out_len);
	TBONDISecurityExecution_Unlock(self);

	return ret;
}

slim_int
TBONDISecurityExecution_PromptCacheInfo(TBONDISecurityExecution self,
										  TBONDISecurityPromptCacheInfo **out_info, slim_int *out_num)
{
	iTBONDISecurityExecution *iself;
	slim_int ret;

	iself = TBONDISecurityExecution_Lock(self);
	ret = TBONDISecurityDecision_PromptCacheInfo(&iself->fPDP, out_info, out_num);
	TBONDISecurityExecution_Unlock(self);

	return ret;
}

void
TBONDISecurityExecution_ClearPromptData(TBONDISecurityExecution self)
{
	iTBONDISecurityExecution *iself;

	iself = TBONDISecurityExecution_Lock(self);
	TBONDISecurityDecision_ClearPromptData(&iself->fPDP);
	TBONDISecurityExecution_Unlock(self);
}

/* TBONDISecurityInformation */

slim_int
TBONDISecurityInformation_Initialize(TBONDISecurityInformation *self, slim_opaque in_user_data)
{
	self->fUserData = in_user_data;
	self->fGetSubjectAttributeProc = slim_nil;

	return SLIM_E_OK;
}

void
TBONDISecurityInformation_Finalize(TBONDISecurityInformation *self)
{
}

void
TBONDISecurityInformation_SetSubjectAttributeCallback(TBONDISecurityInformation *self, BONDISecurityInformation_GetSubjectAttributeProc in_get_func,
													  BONDISecurityInformation_FinalizeSubjectAttributeProc in_finalize_func)
{
	self->fGetSubjectAttributeProc = in_get_func;
	self->fFinalizeSubjectAttributeProc = in_finalize_func;
}

slim_int
TBONDISecurityInformation_GetSubjectAttributeInfo(TBONDISecurityInformation *self, TBONDISubjectAttributeInfo *out_info)
{
	SLIM_ASSERT(self->fGetSubjectAttributeProc != slim_nil);
	return self->fGetSubjectAttributeProc(self->fUserData, out_info);
}

slim_int
TBONDISecurityInformation_FinalizeSubjectAttributeInfo(TBONDISecurityInformation *self, TBONDISubjectAttributeInfo *in_info)
{
	SLIM_ASSERT(self->fFinalizeSubjectAttributeProc != slim_nil);
	return self->fFinalizeSubjectAttributeProc(self->fUserData, in_info);
}

slim_int
TBONDISecurityInformation_GetResourceAttributeInfo(TBONDISecurityInformation *self, TBONDISecurityManager in_manager, slim_char *in_feature, slim_opaque in_jscustom_mgr,
		slim_pix in_method_pix, slim_opaque in_argv, slim_int in_argc, TBONDIResourceAttributeInfo *out_info)
{
	return slimBondiGetResourceAttributePeer((slim_opaque)in_manager, in_feature, in_jscustom_mgr, in_method_pix, in_argv, in_argc, out_info);
}

slim_int
TBONDISecurityInformation_GetEnvironmentAttributeInfo(TBONDISecurityInformation *self, TBONDIEnvironmentAttributeInfo *out_info)
{
	return slimBondiGetEnvironmentAttrPeer(out_info);
}

/* TBONDISubjectAttributeInfo */

void
TBONDISubjectAttributeInfo_Initialize(TBONDISubjectAttributeInfo *self)
{
	slim_memset(self, 0, sizeof(TBONDISubjectAttributeInfo));
}

void
TBONDISubjectAttributeInfo_Finalize(TBONDISubjectAttributeInfo *self)
{
	self->fID = slim_nil;
	self->fName = slim_nil;
	self->fVersion = slim_nil;
	self->fInstallURI = slim_nil;
	self->fWidgetAttribute.fID = slim_nil;
	self->fWidgetAttribute.fVersion = slim_nil;
	self->fNetworkAccesses = 0;
	self->fNetworkAccessList = slim_nil;
	self->fDistributorKeyInfo.fKeyCN = slim_nil;
	self->fDistributorKeyInfo.fKeyRootCN = slim_nil;
	self->fAuthorKeyInfo.fKeyCN = slim_nil;
	self->fAuthorKeyInfo.fKeyRootCN = slim_nil;
}

/* TBONDIResourceAttributeInfo */

slim_int
TBONDIResourceAttributeInfo_Initialize(TBONDIResourceAttributeInfo *self)
{
	slim_memset(self, 0, sizeof(TBONDIResourceAttributeInfo));
	return SLIM_E_OK;
}

void
TBONDIResourceAttributeInfo_Finalize(TBONDIResourceAttributeInfo *self)
{
	/* DeviceCapList and Feature will be free by TJSCustomManager */
}


#ifdef SLIM_CONFIG_DEBUG_WIDGET_BONDI_SECURITYMGR_TEST

static void
TBONDISecurityManager_TEST_glob(void)
{
	TString match_str;
	slim_char *attr_str;
	slim_int len;
	slim_int result;
	TBONDISecurityManager self;

	self = BONDISecurityManager_New(slim_nil);

	match_str = String_NewCS(SLIM_T("*"));
	attr_str = SLIM_T("test");
	len = slim_strlen(attr_str);
	result = TBONDISecurityManager_Match(self, match_str, attr_str, len, SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	SLIM_ASSERT(result == SLIM_E_OK);
	TString_Delete(match_str);

	match_str = String_NewCS(SLIM_T("????"));
	attr_str = SLIM_T("test");
	len = slim_strlen(attr_str);
	result = TBONDISecurityManager_Match(self, match_str, attr_str, len, SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	SLIM_ASSERT(result == SLIM_E_OK);
	TString_Delete(match_str);

	match_str = String_NewCS(SLIM_T("!^$.*+?()]{}|"));
	attr_str = SLIM_T("!^$.abc+d()]{}|");
	len = slim_strlen(attr_str);
	result = TBONDISecurityManager_Match(self, match_str, attr_str, len, SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	SLIM_ASSERT(result == SLIM_E_OK);
	TString_Delete(match_str);

	match_str = String_NewCS(SLIM_T("\\!\\^\\$\\\\\\.\\*\\+\\?\\(\\)\\[\\]\\{\\}\\|"));
	attr_str = SLIM_T("!^$\\.*+?()[]{}|");
	len = slim_strlen(attr_str);
	result = TBONDISecurityManager_Match(self, match_str, attr_str, len, SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	SLIM_ASSERT(result == SLIM_E_OK);
	TString_Delete(match_str);

	match_str = String_NewCS(SLIM_T("\\a\\b\\c\\d\\e\\f\\g\\h\\i\\j\\k\\l\\m\\n\\o\\p\\q\\r\\s\\t\\u\\v\\w\\x\\y\\z\\A\\B\\C\\D\\E\\F\\G\\H\\I\\J\\K\\L\\M\\N\\O\\P\\Q\\R\\S\\T\\U\\V\\W\\X\\Y\\Z\\0\\1\\2\\3\\4\\5\\6\\7\\8\\9"));
	attr_str = SLIM_T("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789");
	len = slim_strlen(attr_str);
	result = TBONDISecurityManager_Match(self, match_str, attr_str, len, SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	SLIM_ASSERT(result == SLIM_E_OK);
	TString_Delete(match_str);

	match_str = String_NewCS(SLIM_T("[!a][^a][$][.][*][+][?][(][)][[][]][{][}][|]"));
	attr_str = SLIM_T("b^$.*+?()[]{}|");
	len = slim_strlen(attr_str);
	result = TBONDISecurityManager_Match(self, match_str, attr_str, len, SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	SLIM_ASSERT(result == SLIM_E_OK);
	TString_Delete(match_str);

	match_str = String_NewCS(SLIM_T("[a!][a^][a$][a.][a*][a+][a?][a(][a)][a[][a][a{][a}][a|]"));
	attr_str = SLIM_T("!^$.*+?()[a{}|");
	len = slim_strlen(attr_str);
	result = TBONDISecurityManager_Match(self, match_str, attr_str, len, SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	SLIM_ASSERT(result == SLIM_E_OK);
	TString_Delete(match_str);

	match_str = String_NewCS(SLIM_T("[\\!][\\^][\\$][\\\\][\\.][\\*][\\+][\\?][\\(][\\)][\\[][\\]][\\{][\\}][\\|]"));
	attr_str = SLIM_T("!^$\\.*+?()[]{}|");
	len = slim_strlen(attr_str);
	result = TBONDISecurityManager_Match(self, match_str, attr_str, len, SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	SLIM_ASSERT(result == SLIM_E_OK);
	TString_Delete(match_str);

	match_str = String_NewCS(SLIM_T("[\\a][\\b][\\c][\\d][\\e][\\f][\\g][\\h][\\i][\\j][\\k][\\l][\\m][\\n][\\o][\\p][\\q][\\r][\\s][\\t][\\u][\\v][\\w][\\x][\\y][\\z][\\A][\\B][\\C][\\D][\\E][\\F][\\G][\\H][\\I][\\J][\\K][\\L][\\M][\\N][\\O][\\P][\\Q][\\R][\\S][\\T][\\U][\\V][\\W][\\X][\\Y][\\Z][\\0][\\1][\\2][\\3][\\4][\\5][\\6][\\7][\\8][\\9]"));
	attr_str = SLIM_T("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789");
	len = slim_strlen(attr_str);
	result = TBONDISecurityManager_Match(self, match_str, attr_str, len, SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	SLIM_ASSERT(result == SLIM_E_OK);
	TString_Delete(match_str);

	/* tests for multi byte character */
	match_str = String_NewCS(SLIM_T("*"));
	attr_str = SLIM_T("\xE3\x81\x82\xE3\x81\x84\xE3\x81\x86");
	len = slim_strlen(attr_str);
	result = TBONDISecurityManager_Match(self, match_str, attr_str, len, SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	SLIM_ASSERT(result == SLIM_E_OK);
	TString_Delete(match_str);

	match_str = String_NewCS(SLIM_T("\xE3\x81\x82\xE3\x81\x84\xE3\x81\x86?"));
	attr_str = SLIM_T("\xE3\x81\x82\xE3\x81\x84\xE3\x81\x86\xE3\x81\x81");
	len = slim_strlen(attr_str);
	result = TBONDISecurityManager_Match(self, match_str, attr_str, len, SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	SLIM_ASSERT(result == SLIM_E_OK);
	TString_Delete(match_str);

	match_str = String_NewCS(SLIM_T("!\xE3\x81\x82^\xE3\x81\x84$\xE3\x81\x86\\\xE3\x81\x88.\xE3\x81\x8A+\xE3\x81\x8B(\xE3\x81\x8D)\xE3\x81\x8F{\xE3\x81\x91}\xE3\x81\x93|\xE3\x81\x95[!\xE3\x81\x97][\xE3\x81\x99-\xE3\x81\x9D][\\\xE3\x81\x9F]"));
	attr_str = SLIM_T("!\xE3\x81\x82^\xE3\x81\x84$\xE3\x81\x86\xE3\x81\x88.\xE3\x81\x8A+\xE3\x81\x8B(\xE3\x81\x8D)\xE3\x81\x8F{\xE3\x81\x91}\xE3\x81\x93|\xE3\x81\x95\xE3\x81\x95\xE3\x81\x9B\xE3\x81\x9F");
	len = slim_strlen(attr_str);
	result = TBONDISecurityManager_Match(self, match_str, attr_str, len, SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	SLIM_ASSERT(result == SLIM_E_OK);
	TString_Delete(match_str);

	TBONDISecurityManager_Delete(self);
}

void
TBONDISecurityManager_TEST_001(void)
{
	TBONDISecurityManager self;
	iTBONDISecurityManager *iself;
	TBONDIPolicyParser *parser;
	slim_int result, len, index;
	slim_char *xml;
	TWidgetSignatureReferenceXMLInfo ref;
	slim_split_ss referenced_ss;

	xml = SLIM_T(
		"<signed-policy>\n"
		"  <Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n"
		"    <SignedInfo>\n"
		"      <CanonicalizationMethod Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'></CanonicalizationMethod>\n"
		"      <SignatureMethod Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1'></SignatureMethod>\n"
		"      <Reference URI='#securitypolicy1'>\n"
		"        <DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'></DigestMethod>\n"
		"        <DigestValue>FwWOJ5XIpTpUc8yHvCWV7aiwnlE=</DigestValue>\n"
		"      </Reference>\n"
		"      <Reference URI='#securitypolicy2'>\n"
		"        <DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'></DigestMethod>\n"
		"        <DigestValue>xSFBCFxYCgH8OLKt1HJu5xoazTA=</DigestValue>\n"
		"      </Reference>\n"
		"    </SignedInfo>\n"
		"    <SignatureValue>axTlcgQXNysjJEKKh95yN+cnxpQcfGU/uRiJKveFfTMm/EpPqgHVJymOgPQx0SDb5Ot+JZpmamBJcfL4rZg3y1mVyha/8rAmbDzk+sh+aDVUTvMu7v28DpwksCiFDEjO0aG6pHpPTmIoztqbD5WUKHkNw+SSG3/4vSl1YAgOzLg=</SignatureValue>\n"
		"    <KeyInfo>\n"
		"      <X509Data>\n"
		"        <X509Certificate>MIIECjCCA3OgAwIBAgIJAJCdHEhKav9XMA0GCSqGSIb3DQEBBQUAMIG1MQswCQYDVQQGEwJKUDEOMAwGA1UECBMFVG9reW8xEzARBgNVBAcTCkNoaXlvZGEta3UxGTAXBgNVBAoTEEFDQ0VTUyBDTy4sIExURC4xHzAdBgNVBAsUFlJlc2VhcmNoICYgRGV2ZWxvcG1lbnQxEzARBgNVBAMTCkhpcm8gT0dBV0ExMDAuBgkqhkiG9w0BCQEWIUhpcm9ub3JpLk9nYXdhQGFjY2Vzcy1jb21wYW55LmNvbTAeFw0wODA2MDYxMDMzMThaFw0xODA2MDQxMDMzMThaMIG1MQswCQYDVQQGEwJKUDEOMAwGA1UECBMFVG9reW8xEzARBgNVBAcTCkNoaXlvZGEta3UxGTAXBgNVBAoTEEFDQ0VTUyBDTy4sIExURC4xHzAdBgNVBAsUFlJlc2VhcmNoICYgRGV2ZWxvcG1lbnQxEzARBgNVBAMTCkhpcm8gT0dBV0ExMDAuBgkqhkiG9w0BCQEWIUhpcm9ub3JpLk9nYXdhQGFjY2Vzcy1jb21wYW55LmNvbTCBnzANBgkqhkiG9w0BAQEFAAOBjQAwgYkCgYEAvHz6L5d/3kU2dmg4rYlKcpqW9KS0V6ebL41CAzI6UpHkOosU/OYkQOHJCcCWPf09ZRMVTCzvtcvUQ6YDmMbxxOr9WxBuG0STVjzqrilYaubIuJ9Y/mW1MaB+PL5S0n72rbult/EcEni8mj+maGCw3TzvuLVO79L3wNxvPgPOj2cCAwEAAaOCAR4wggEaMB0GA1UdDgQWBBQHnVJQHT4D527ahIAgTnUf9smJRTCB6gYDVR0jBIHiMIHfgBQHnVJQHT4D527ahIAgTnUf9smJRaGBu6SBuDCBtTELMAkGA1UEBhMCSlAxDjAMBgNVBAgTBVRva3lvMRMwEQYDVQQHEwpDaGl5b2RhLWt1MRkwFwYDVQQKExBBQ0NFU1MgQ08uLCBMVEQuMR8wHQYDVQQLFBZSZXNlYXJjaCAmIERldmVsb3BtZW50MRMwEQYDVQQDEwpIaXJvIE9HQVdBMTAwLgYJKoZIhvcNAQkBFiFIaXJvbm9yaS5PZ2F3YUBhY2Nlc3MtY29tcGFueS5jb22CCQCQnRxISmr/VzAMBgNVHRMEBTADAQH/MA0GCSqGSIb3DQEBBQUAA4GBADN7/pkIR4Jmds54Kj9RDHIDny7uHeOLQgLlIy6nAEDF1zB1Ij6d6w8B0YzpfEPJQ6h/YgmNopB8AwbhYRgqh/vCj50P+WkMzQi0CYSy77DL7Mpn8rVHZ6JW6XulxQ4t7kS3PO2UGucGL2NNZCBDZI9XcNR60GGf2K3UmBVFqXR+</X509Certificate>\n"
		"      </X509Data>\n"
		"    </KeyInfo>\n"
		"  </Signature>\n"
		"  <policy id='securitypolicy1'>\n"
		"    <rule>\n"
		"      <condition>\n"
		"        <resource-match attr='api-feature' func='equal' >\n"
		"          <resource-attr attr='api-feature' />\n"
		"        </resource-match>\n"
		"      </condition>\n"
		"    </rule>\n"
		"  </policy>\n"
		"  <policy id='securitypolicy2'>\n"
		"    <rule>\n"
		"      <condition>\n"
		"        <resource-match attr='api-feature' func='equal' >\n"
		"          <resource-attr attr='api-feature' />\n"
		"        </resource-match>\n"
		"      </condition>\n"
		"    </rule>\n"
		"  </policy>\n"
		"</signed-policy>\n");

	len = slim_strlen(xml);

	self = BONDISecurityManager_New(slim_nil);
	iself = TBONDISecurityManager_Lock(self);

	parser = &iself->fPolicyParser;

	result = TBONDIPolicyParser_ApplyPolicyXML(parser, xml, len);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(0 < parser->fSignatureSS.len);

	result = TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&parser->fSignatureInfo, 0, &ref);
	SLIM_ASSERT(result == SLIM_E_OK);
	result = TBONDIPolicyParser_GetPolicyBaseSS(parser, ref.fURI, &referenced_ss, &index);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(index == 0);

	result = TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&parser->fSignatureInfo, 1, &ref);
	SLIM_ASSERT(result == SLIM_E_OK);
	result = TBONDIPolicyParser_GetPolicyBaseSS(parser, ref.fURI, &referenced_ss, &index);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(index == 1);

	result = TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&parser->fSignatureInfo, 2, &ref);
	SLIM_ASSERT(result == SLIM_E_INVAL);

	TBONDISecurityManager_Unlock(self);
	TBONDISecurityManager_Delete(self);
}

SLIM_API void
TBONDISecurityManager_TEST(void)
{
	TBONDISecurityManager_TEST_glob();
	TBONDISecurityManager_TEST_001();
}

#endif /* SLIM_CONFIG_DEBUG_WIDGET_BONDI_SECURITYMGR_TEST */

#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
