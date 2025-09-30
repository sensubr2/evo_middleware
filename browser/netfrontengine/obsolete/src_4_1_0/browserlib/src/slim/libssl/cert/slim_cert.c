/*
	slim_cert.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

#define SLIM_CONFIG_CERT_UTF8_AS_PRINTABLE
#ifdef SLIM_CONFIG_CERT_UTF8_AS_PRINTABLE
#define SLIM_CERTDN_IS_BINARY(type) ((type) != SLIM_CERT_RDN_STRTYPE_PRNTSTR && \
									 (type) != SLIM_CERT_RDN_STRTYPE_UTF8STR    )
#else
#define SLIM_CERTDN_IS_BINARY(type)	((type) != SLIM_CERT_RDN_STRTYPE_PRNTSTR)
#endif

/*=======================
	Distinguished Name
 =======================*/

SLIM_API slim_bool
TCertDN_BeginPeekRDN(TCertDN *self, slim_int in_attr)
{
	slim_int len_octs, len;

	len_octs = TBER_DecodeLength(self->fData + 1, self->fLen - 1, &len);
	if (len_octs < 0)
		return slim_false;

	self->fPeekAttr = in_attr;
	self->fPeekCur = self->fData + 1 + len_octs;	/* skip tag and length */
	self->fRDNLen = 0;

	return slim_true;
}

slim_int
TCertDN_PeekName(TCertDN *self, TCertName *out_name)
{
	slim_int result;
	slim_byte *cur, *end;
	slim_int attr, len, rdn_len;

	SLIM_ENTER(TCertDN_PeekName);

	if (self->fPeekCur == slim_nil)
		return SLIM_E_GENERIC;

	result = SLIM_E_NOTFOUND;

	cur = self->fPeekCur;
	end = self->fData + self->fLen;
	attr = self->fPeekAttr;
	rdn_len = self->fRDNLen;

	while (cur < end) {
		if (rdn_len <= 0) {
			slim_int cur_len;
			cur_len = end - cur;
			len = TBER_DecodeLength(cur + 1, cur_len - 1, &rdn_len);
			if (len < 0) {
				result = SLIM_E_GENERIC;
				break;
			}
			cur += (1 + len);
		}

		len = TBER_DecodeNameAttrVal(cur, rdn_len, out_name);
		if (len < 0 || len > rdn_len || cur + len > end) {
			result = SLIM_E_GENERIC;
			break;
		}

		cur += len;
		rdn_len -= len;

		if (attr == SLIM_BER_OID_DN_ALL || out_name->fAttr == attr) {
			self->fPeekCur = cur;
			self->fRDNLen = rdn_len;
			result = SLIM_E_OK;
			break;
		}
	}

	return result;
}

SLIM_API slim_int
TCertDN_PeekRDN(TCertDN *self, slim_char **out_str)
{
	TCertName name;

	SLIM_ENTER(TCertDN_PeekRDN);

	if (TCertDN_PeekName(self, &name) != SLIM_E_OK)
		return -1;

	if (out_str)
		*out_str = name.fStr;

	self->fAttr = name.fAttr;
	self->fStrType = name.fStrType;

	return name.fStrLen;
}

SLIM_API void
TCertDN_EndPeekRDN(TCertDN *self)
{
	self->fPeekAttr = SLIM_CERT_NAME_UNKNOWN;
	self->fPeekCur = slim_nil;
}

static slim_bool
slim_cert_is_same_string(TCertName *in_name1, TCertName *in_name2)
{
	slim_split_ss ss1[2], ss2[2];
	slim_bool splitted1, splitted2;

	/* 
		(slim_char *)TCertName::fStr is type-safe 
		because TCertName::fStrType is PRINTABLE STRING
	*/
	SLIM_SPLIT_SS_SET(ss1[0], (slim_char *)in_name1->fStr, in_name1->fStrLen);
	SLIM_SPLIT_SS_SET(ss2[0], (slim_char *)in_name2->fStr, in_name2->fStrLen);

	/* remove leading and trailing white space */
	slim_ss_zapwhite(&ss1[0].s, &ss1[0].len);
	slim_ss_zapwhite(&ss2[0].s, &ss2[0].len);

	for (;;) {
		splitted1 = slim_splbefore_span(ss1, SLIM_T(" "));
		splitted2 = slim_splbefore_span(ss2, SLIM_T(" "));

		if ((splitted1 && !splitted2) || (!splitted1 && splitted2))
			break;

		splitted1 = slim_splbefore_delim(ss1, SLIM_T(" "));
		splitted2 = slim_splbefore_delim(ss2, SLIM_T(" "));

		if (splitted1 && splitted2) {
			if (!slim_ss_istreq_ss(ss1[1].s, ss1[1].len, ss2[1].s, ss2[1].len))
				break;
		} else if (!splitted1 && !splitted2) {
			/* last substring */
			return slim_ss_istreq_ss(ss1[1].s, ss1[1].len, ss2[1].s, ss2[1].len);
		} else {
			break;
		}
	}

	return slim_false;
}

/* see RFC3280 4.1.2.4 Issuer */

slim_bool
TCertDN_IsSameSS(TCertDN *self, slim_byte *in_str, slim_int in_len)
{
	TCertDN dn;
	slim_bool same;
	slim_int result1, result2;
	TCertName name1, name2;

	dn.fData = in_str;
	dn.fLen = in_len;

	same = slim_false;

	if (!TCertDN_BeginPeekRDN(self, SLIM_BER_OID_DN_ALL))
		return slim_false;

	if (!TCertDN_BeginPeekRDN(&dn, SLIM_BER_OID_DN_ALL)) {
		TCertDN_EndPeekRDN(self);
		return slim_false;
	}

	for (;;) {
		result1 = TCertDN_PeekName(self, &name1);
		result2 = TCertDN_PeekName(&dn, &name2);

		if (result1 == SLIM_E_NOTFOUND && result2 == SLIM_E_NOTFOUND) {
			/* end of RDN SEQUENCE */
			same = slim_true;
			break;
		} else if (result1 != SLIM_E_OK || result2 != SLIM_E_OK) {
			break;
		} else if (name1.fAttr != name2.fAttr) {
			/*
				DN :: SEQUENCE OF RDN and 
				there is an order to the components of SET in DER encoding.
				therefore, self is not equal to in_dn if name1.fAttr != name2.fAttr
			*/
			break;
		}

		/*
			(a) attribute values encoded in different types 
				(e.g., PrintableString and BMPString) MAY be assumed to represent different strings;
		*/
		if (name1.fStrType != name2.fStrType)
			break;

		/*
		 * Ugh!: If you want to treat UTF-8 string as case-sensitive string, you
		 * Ugh!: should replace the following condition with SLIM_CERTDN_IS_BINARY(name1.fStrType).
		 */
		if (name1.fStrType != SLIM_CERT_RDN_STRTYPE_PRNTSTR) {
			/*
				(b) attribute values in types other than PrintableString are case sensitive 
					(this permits matching of attribute values as binary objects);
			*/
			if (name1.fStrLen != name2.fStrLen || slim_memcmp(name1.fStr, name2.fStr, name2.fStrLen) != 0)
				break;
		} else {
			/*
				(c) attribute values in PrintableString are not case sensitive 
					(e.g., "Marianne Swanson" is the same as "MARIANNE SWANSON"); and

				(d) attribute values in PrintableString are compared after removing leading 
					and trailing white space and converting internal substrings of one 
					or more consecutive white space characters to a single space
			*/
			if (!slim_cert_is_same_string(&name1, &name2))
				break;
		}
	}

	TCertDN_EndPeekRDN(&dn);
	TCertDN_EndPeekRDN(self);

	return same;
}


/*================
	Certificate
 ================*/

/*----------
	Local
 ----------*/

static slim_int
TCert_CheckServerCN(TCert *self, slim_char *in_name, slim_bool in_check_server_cn)
{
	slim_int len;
	slim_int name_len;
	slim_char *cn, *p;

	slim_int result = SLIM_CERT_E_INVALID_CN;
	slim_split_ss domain, cert[2], host;
	slim_bool ok;

	if (!TCert_BeginPeekSubjectRDN(self, SLIM_CERT_NAME_CN))
		return SLIM_CERT_E_INVALID_CN;

	name_len = slim_strlen(in_name);

	while ((len = TCert_PeekSubjectRDN(self, &cn)) > 0) {

		if (!in_check_server_cn) {
			result = SLIM_CERT_E_OK;
			break;
		}

		SLIM_SPLIT_SS_SET(domain, in_name, name_len);
		SLIM_SPLIT_SS_SET(host, in_name, name_len);
		SLIM_SPLIT_SS_SET(cert[0], cn, len);

		if ((len > 2) && (slim_memcmp(cert[0].s, SLIM_T("*."), 2) == 0)) {
			ok = slim_spltoken_delim(cert, SLIM_T("*"));
			if (!ok || cert[0].len != 0) {
				/* cert(CN) contains delimiter only */
				/* OR contains several delimiter. */
				continue;
			}
			host.len -= cert[1].len;
			if (host.len <= 0) {
				continue;
			}
			p = slim_memchr(host.s, SLIM_C('.'), host.len);
			if (p) {
				/* domain name has several hosts. */
				/* e.g.) host1.host2.example.com */
				continue;
			}
			SLIM_SS_FORWARD(domain.s, domain.len, host.len);
			if (SLIM_CERTDN_IS_BINARY(TCert_PeekSubjectRDNStrType(self))) {
				/* case-sensitive : same != SAME */
				if (slim_memcmp(domain.s, cert[1].s, cert[1].len) == 0) {
					result = SLIM_CERT_E_OK;
					break;
				}
			} else {
				/* case-insensitive : same == SAME */
				if (slim_ss_istreq_ss(domain.s, domain.len, cert[1].s, cert[1].len)) {
					result = SLIM_CERT_E_OK;
					break;
				}
			}
			continue;
		} else if (len != name_len) {
			continue;
		}

		if (SLIM_CERTDN_IS_BINARY(TCert_PeekSubjectRDNStrType(self))) {
			/* case-sensitive : same != SAME */
			if (slim_memcmp(cn, in_name, name_len) == 0) {
				result = SLIM_CERT_E_OK;
				break;
			}
		} else {
			/*
			 * case-insensitive : same == SAME
			 *
			 * in_name doesn't include any white-spaces because of in_name is domain part of URL.
			 * Therefore, we don't need to use slim_cert_is_same_string to compare strings.
			 */
			if (slim_ss_istreq_ss(in_name, name_len, cn, len)) {
				result = SLIM_CERT_E_OK;
				break;
			}
		}
	}

	TCert_EndPeekSubjectRDN(self);
	return result;
}

static slim_int
TCert_CheckBasicConstraints(TCert *self, slim_int in_depth)
{
	SLIM_ASSERT(in_depth >= 0);

	/* no bc extension if self->fVersion != 3 */
	if (self->fVersion != 3 || in_depth == 0)	/* in_depth == 0 : end entity */
		return SLIM_CERT_E_OK;

	/* in_depth > 0 */
	if (self->fIsCA == SLIM_CERT_BC_CA) {
		if (self->fPathDepth == -1)
			return SLIM_CERT_E_OK;
		return (in_depth - 1 > self->fPathDepth ? SLIM_CERT_E_BASIC_CONSTRAINTS : SLIM_CERT_E_OK);
	} else if (self->fNetscapeCertType & SLIM_CERT_NS_CERT_TYPE_SSL_CA_CERT) {
		return SLIM_CERT_E_OK;
	} else {
		return SLIM_CERT_E_BASIC_CONSTRAINTS;
	}
}

static slim_int
TCert_CheckKeyUsage(TCert *self, slim_word in_usage)
{
	slim_int result;

	if (self->fVersion != 3 || self->fKeyUsage == 0)
		return SLIM_CERT_E_OK;

	result = ((self->fKeyUsage & in_usage) == in_usage ? SLIM_CERT_E_OK : SLIM_CERT_E_KEY_USAGE);

	if (self->fIsCA != SLIM_CERT_BC_CA
		&& !(self->fNetscapeCertType & SLIM_CERT_NS_CERT_TYPE_SSL_CA_CERT)
		&& (self->fKeyUsage & SLIM_CERT_KU_KEY_CERT_SIGN))
		result = SLIM_CERT_E_KEY_USAGE;

	return result;
}

static slim_int
TCert_CheckExtKeyUsage(TCert *self, slim_int in_rec_flag)
{
	slim_int eku;

	if (self->fVersion != 3 || self->fExtKeyUsage == 0)
		return SLIM_CERT_E_OK;

	eku = 0;

	if (in_rec_flag & SLIM_CDBREC_FLAG_TRUST_FOR_SERVER)
		eku |= SLIM_CERT_EKU_SRVR_AUTH;
	if (in_rec_flag & SLIM_CDBREC_FLAG_TRUST_FOR_CLIENT)
		eku |= SLIM_CERT_EKU_CLNT_AUTH;

	return ((self->fExtKeyUsage & eku) == eku ? SLIM_CERT_E_OK : SLIM_CERT_E_KEY_USAGE);
}


/*--------
	API
 --------*/

SLIM_API TCert *
Cert_NewX(slim_bool in_alloc_store_item)
{
	TCert *cert;

	SLIM_FROM_PUSH(SLIM_SSL_FROM_SSL);
	cert = (TCert *)slim_memory_zeroalloc(sizeof(TCert));
	SLIM_FROM_POP();
	if (cert == slim_nil)
		return slim_nil;

	if (in_alloc_store_item) {
		SLIM_FROM_PUSH(SLIM_SSL_FROM_SSL);
		cert->fStoreItem = slim_memory_zeroalloc(sizeof(TCertStoreItem));
		SLIM_FROM_POP();
		if (cert->fStoreItem == slim_nil) {
			slim_memory_free(cert);
			return slim_nil;
		}
		cert->fStoreItem->fCertType = SLIM_CERT_TYPE_NONE;
		cert->fStoreItem->fStoreType = SLIM_CERT_STORE_TYPE_NONE;
	}

	cert->fIsCA = SLIM_CERT_BC_NONE;
	cert->fPathDepth = -1;
#ifdef SLIM_CONFIG_CRYPT_USE_RSA
	TRSAPrivateKey_Initialize(&cert->fPublicKey);
#endif

	return cert;
}

SLIM_API void
TCert_Delete(TCert *self)
{
#ifdef SLIM_CONFIG_CRYPT_USE_RSA
	TRSAPublicKey_Finalize(&self->fPublicKey);
#endif
	if (self->fStoreItem != slim_nil)
		slim_memory_free(self->fStoreItem);
	slim_memory_free(self);
}

/*
	Decoder
*/
SLIM_API slim_int
TCert_Decode(TCert *self, slim_byte *in_der, slim_int in_len)
{
	switch (TBER_DecodeCert(in_der, in_len, self)) {
	case SLIM_BER_E_OK:
		return SLIM_CERT_E_OK;
	default:
		return SLIM_CERT_E_DECODE;
	}
}

/*
	Peek serial number
*/
SLIM_API slim_int
TCert_PeekSerialNumber(TCert *self, slim_char **out_str)
{
	if (out_str)
		*out_str = (slim_char *)(self->fSerNo.fData);
	return self->fSerNo.fLen;
}

static void
TCertAltName_BeginPeek(TCertAltName *self, TCertPeekCookie_AltName *in_cookie, slim_int in_type)
{
	SLIM_ENTER(TCertAltName_BeginPeekAltName);

	in_cookie->fPeekType = in_type;
	in_cookie->fOffset = 0;
}

static slim_int
TCertAltName_Peek(TCertAltName *self, TCertPeekCookie_AltName *in_cookie, slim_byte **out_str)
{
	slim_int len = -1;

	SLIM_ENTER(TCertAltName_Peek);

	SLIM_ASSERT(in_cookie->fPeekType >= 0);
	SLIM_ASSERT(in_cookie->fOffset >= 0);
	SLIM_ASSERT(out_str);

	*out_str = slim_nil;

	if (self->fPtr) {
		slim_byte *der;
		TCertGN gn;
		slim_int gn_len;

		der = self->fPtr + in_cookie->fOffset;

		while (in_cookie->fOffset < self->fLen) {
			gn_len = TBER_DecodeGN(der, self->fLen - in_cookie->fOffset, &gn);
			if (gn_len < 0)
				break;

			der += gn_len;
			in_cookie->fOffset += gn_len;

			if (in_cookie->fPeekType == SLIM_BER_GN_TYPE_ALL || gn.fType == in_cookie->fPeekType) {
				*out_str = gn.fData;
				len = gn.fLen;
				break;
			}
		}
	}

	return len;
}

static void
TCertAltName_EndPeek(TCertAltName *self, TCertPeekCookie_AltName *in_cookie)
{
	in_cookie->fPeekType = -1;
	in_cookie->fOffset = -1;
}

void
TCert_BeginPeekSubjAltName(TCert *self, TCertPeekCookie *in_cookie, slim_int in_type)
{
	TCertAltName_BeginPeek(&self->fSubjAltName, (TCertPeekCookie_AltName *)(in_cookie), in_type);
}

slim_int
TCert_PeekSubjAltName(TCert *self, TCertPeekCookie *in_cookie, slim_byte **out_str)
{
	return TCertAltName_Peek(&self->fSubjAltName, (TCertPeekCookie_AltName *)in_cookie, out_str);
}

void
TCert_EndPeekSubjAltName(TCert *self, TCertPeekCookie *in_cookie)
{
	TCertAltName_EndPeek(&self->fSubjAltName, (TCertPeekCookie_AltName *)in_cookie);
}

slim_int
TCert_BeginPeekExtension(TCert *self, TCertPeekCookie *out_cookie, slim_int in_extn_id)
{
	slim_int result;

	if (self->fExtensionsPtr == slim_nil || self->fExtensionsLen <= 0) {
		return SLIM_E_NOTFOUND;
	}

	result = ASN1_DecodeObject(SLIM_X509_Extensions, self->fExtensionsPtr,
		self->fExtensionsLen, &out_cookie->uExtension.fExtensions);
	if (result != SLIM_E_OK) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	out_cookie->uExtension.fExtnID = in_extn_id;
	TASN1Iterator_Initialize(
		&out_cookie->uExtension.fIterator, &out_cookie->uExtension.fExtensions);

	return SLIM_E_OK;
}

slim_int
TCert_PeekExtension(TCert *self, TCertPeekCookie *inout_cookie, TX509Extension *out_extension)
{
	slim_int result, extn_id;
	TASN1Iterator *iterator;

	SLIM_ASSERT(out_extension != slim_nil);

	extn_id = inout_cookie->uExtension.fExtnID;
	iterator = &inout_cookie->uExtension.fIterator;

	for (;;) {
		result = TASN1Iterator_Next(iterator, out_extension);
		if (result == SLIM_E_OK) {
			if (extn_id == SLIM_A1OID_UNDEFINED ||
				extn_id == TASN1Object_ToOIDInfoID(&out_extension->fExtnID)) {
				return SLIM_E_OK;
			}
		} else {
			break;
		}
	}

	return SLIM_E_NOTFOUND;
}

void
TCert_EndPeekExtension(TCert *self, TCertPeekCookie *inout_cookie)
{
	TASN1Iterator_Finalize(&inout_cookie->uExtension.fIterator);
}

/*
	Verify
*/
slim_int
TCert_Verify(TCert *self, TCert *in_issuer, slim_int in_flag)
{
	slim_int result = 0;
	slim_int status = SLIM_CERT_E_OK;

	if (in_issuer) {
		if (!TCertDN_IsSame(&self->fIssuer, &in_issuer->fSubject)) {
			status = SLIM_CERT_E_BAD_CHAIN;
		} else if (self->fSignAlgo == SLIM_CERT_SIGN_ALGO_UNKNOWN) {
			status = SLIM_CERT_E_SIGN_ALGO;
		} else {
			/* Verify the sign */
#ifdef SLIM_CONFIG_CRYPT_USE_RSA
			result = TRSAPublicKey_Verify(&in_issuer->fPublicKey, self->fSignAlgo,
				self->fInfo, self->fInfoLen, self->fSign, self->fSignLen);
			if (result == SLIM_E_OK) {
				status = SLIM_CERT_E_OK;
			} else if (result == SLIM_CRYPT_RSA_E_ALGO) {
				status = SLIM_CERT_E_SIGN_ALGO;
			} else {
				status = SLIM_CERT_E_VERIFY;
			}
#endif
			if ((in_flag & SLIM_CERT_CHECK_LOOP) != 0 && TCertDN_IsSame(&self->fSubject, &in_issuer->fIssuer))
				status |= SLIM_CERT_E_BAD_CHAIN;
		}
	}

	return status;
}

/*
	Check
*/
slim_int
TCert_Check(TCert *self, slim_int in_rec_flag, slim_int in_check_flags, slim_int in_depth,
			slim_char *in_name, slim_time *in_time, TCertDBManager *in_mgr)
{
	slim_int result = SLIM_CERT_E_OK;
	slim_bool check_server_cn = slim_true;

	/* Check the time validation of subject */
	if (in_time == slim_nil || 
		slim_time_cmp_less_than(in_time, &self->fValidityStart) || 
		slim_time_cmp_greater_than(in_time, &self->fValidityEnd))
		result |= SLIM_CERT_E_EXPIRED;

	if (in_depth == 0) {	/* end entity */
		if ((in_rec_flag & SLIM_CDBREC_FLAG_TRUST_FOR_SERVER) != 0) {
			/* CN */
			if ((in_check_flags & SLIM_CERT_CHECK_CN) != 0&& in_name != slim_nil) {
				/* only server cert */
				check_server_cn = (in_check_flags & SLIM_CERT_NO_CHECK_SERVER_CN) ? slim_false : slim_true;
				result |= TCert_CheckServerCN(self, in_name, check_server_cn);
			}
			/* key usage */
			if ((in_check_flags & SLIM_CERT_CHECK_KU) != 0)
				result |= TCert_CheckKeyUsage(self, SLIM_CERT_KU_KEY_ENCIPHERMENT);
		} else if ((in_rec_flag & SLIM_CDBREC_FLAG_TRUST_FOR_CLIENT) != 0) {
			/* key usage */
			if ((in_check_flags & SLIM_CERT_CHECK_KU) != 0)
				result |= TCert_CheckKeyUsage(self, SLIM_CERT_KU_DIGITAL_SIGNATURE);
		}
	} else {	/* CA */
		/* key usage */
		if ((in_check_flags & SLIM_CERT_CHECK_KU) != 0)
			result |= TCert_CheckKeyUsage(self, SLIM_CERT_KU_KEY_CERT_SIGN);
	}

	/* basic constraints */
	if ((in_check_flags & SLIM_CERT_CHECK_BC) != 0) {
		if (!TCert_IsRoot(self) || (in_check_flags & SLIM_CERT_NO_CHECK_ROOT_BC) == 0)
			result |= TCert_CheckBasicConstraints(self, in_depth);
	}

	if ((in_rec_flag & SLIM_CDBREC_FLAG_TRUST_FOR_SERVER) != 0) {
		/* extended key usage check */
		if ((in_check_flags & SLIM_CERT_CHECK_EKU) != 0)
			result |= TCert_CheckExtKeyUsage(self, in_rec_flag);

		/* revocation check */
		if ((in_check_flags & SLIM_CERT_CHECK_CRL) != 0 && in_mgr != slim_nil)
			result |= TCertDBManager_CheckRevocation(in_mgr, self, in_rec_flag, slim_nil);
	}

	/*  unsupported critical extensions */
	if ((self->fFlag & SLIM_CERT_FLAG_UNSUPPORTED_CRITICAL_EXTENSIONS) != 0)
		result |= SLIM_CERT_E_UNSUPPORTED_EXTENSIONS;

	return result;
}


/*=====================
	Certificate List
 =====================*/

/*----------
	Local
 ----------*/

static slim_bool
slim_cert_list_cpy_item(TCertListItem *in_src, TCertListItem *in_dst)
{
	if (in_src->fFlag & SLIM_CERTLIST_FLAG_HANDLE) {
		slim_int len;
		slim_handle h;

		len = in_src->u.Hdl.fLen;
		if (len <= 0)
			return slim_false;

		h = slim_handle_alloc(len);
		if (!h)
			return slim_false;

		slim_memcpy(slim_handle_locate(h), slim_handle_locate(in_src->u.Hdl.fHdl), len);
		slim_handle_unlocate(in_src->u.Hdl.fHdl);
		slim_handle_unlocate(h);

		in_dst->fFlag = in_src->fFlag;
		in_dst->fVerificationResults = in_src->fVerificationResults;
		in_dst->u.Hdl.fHdl = h;
		in_dst->u.Hdl.fLen = len;
	}
	else
		*in_dst = *in_src;

	return slim_true;
}

static void
iTCertList_MakeEmpty(iTCertList *self)
{
	slim_int i, len;
	TCertListItem *item;

	len  = TSpecArray_Length(&self->fBase);
	for (i = 0; i < len; ++i) {
		item = TSpecArray_LocateItem(&self->fBase, i);
		if (item->fFlag & SLIM_CERTLIST_FLAG_HANDLE)
			slim_handle_free(item->u.Hdl.fHdl);
		TSpecArray_UnlocateItem(&self->fBase, i);
	}
	TSpecArray_MakeEmpty(&self->fBase);
}

static slim_int
TCertList_RecToIndex(TCertList self, slim_int in_store_type, slim_opaque in_id)
{
	slim_int i, length;
	TCertListItem item;

	SLIM_ASSERT(TCertList_Type(self) == SLIM_CERTLIST_TYPE_BROWSER);

	length = TCertList_Length(self);

	for (i = 0; i < length; ++i) {
		TCertList_GetItem(self, i, &item);
		if ((item.fFlag & SLIM_CERTLIST_FLAG_DELETED) != 0)
			continue;
		if (item.u.Rec.fStoreType == in_store_type && item.u.Rec.fID == in_id)
			break;
	}

	return (i < length ? i : -1);
}

static slim_int
TCertList_DoSerialize(TCertList self, slim_byte *out_buf)
{
	slim_int i, num, len;
	slim_byte *num_ptr, *flag_ptr, *veri_ptr, *len_ptr;
	TCertListItem item;
	slim_byte *src_ptr, *dst_ptr;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	len = 0;
#endif

	SLIM_INT_UNINITIALIZE(len);

	SLIM_ENTER(TCertList_DoSerialize);

	SLIM_ASSERT(out_buf != slim_nil);

	num = TCertList_Length(self);

	num_ptr = out_buf;
	SLIM_POKE_32_NE_UA(num_ptr, num);

	flag_ptr = num_ptr + 4;
	veri_ptr = flag_ptr + (4 * num);
	len_ptr = veri_ptr + (4 * num);
	dst_ptr = len_ptr + (4 * num);

	for (i = 0; i < num; ++i) {
		TCertList_GetItem(self, i, &item);

		SLIM_POKE_32_NE_UA(flag_ptr, item.fFlag | SLIM_CERTLIST_FLAG_SAVE);
		SLIM_POKE_32_NE_UA(veri_ptr, item.fVerificationResults);

		SLIM_ASSERT((item.fFlag & SLIM_CERTLIST_FLAG_HANDLE) != 0);
		if ((item.fFlag & SLIM_CERTLIST_FLAG_HANDLE) != 0) {
			len = item.u.Hdl.fLen;
			SLIM_ASSERT(len >= 0);
			SLIM_POKE_32_NE_UA(len_ptr, len);
			src_ptr = slim_handle_locate(item.u.Hdl.fHdl);
			slim_memcpy(dst_ptr, src_ptr, len);
			slim_handle_unlocate(item.u.Hdl.fHdl);
		}

		flag_ptr += 4;
		veri_ptr += 4;
		len_ptr  += 4;
		dst_ptr  += len;
	}

	return (slim_int)(dst_ptr - out_buf);
}

static slim_int
TCertList_DoDeserialize(TCertList self, slim_byte *in_buf)
{
	slim_byte *num_ptr, *flag_ptr, *veri_ptr, *len_ptr, *src_ptr;
	slim_int i, index, num, flag, veri, len;

	SLIM_ASSERT(in_buf != slim_nil);

	num_ptr = in_buf;
	num = SLIM_PEEK_32_NE_UA(num_ptr);

	flag_ptr = num_ptr + 4;
	veri_ptr = flag_ptr + (4 * num);
	len_ptr = veri_ptr + (4 * num);
	src_ptr = len_ptr + (4 * num);

	for (i = 0; i < num; ++i) {
		flag = SLIM_PEEK_32_NE_UA(flag_ptr);
		veri = SLIM_PEEK_32_NE_UA(veri_ptr);
		len  = SLIM_PEEK_32_NE_UA(len_ptr);

		/* check flag and data. append. */
		if ((flag & SLIM_CERTLIST_FLAG_SAVE) == 0 || 
			(index = TCertList_AppendSS(self, src_ptr, len, flag & ~SLIM_CERTLIST_FLAG_SAVE)) < 0) {
			/* fail */
			return -1;
		}
		TCertList_SetVerificationResults(self, index, veri);

		flag_ptr += 4;
		veri_ptr += 4;
		len_ptr  += 4;
		src_ptr  += len;
	}

	return (slim_int)(src_ptr - in_buf);
}


/*--------
	API
 --------*/

/*
	Create empty list
*/
SLIM_API TCertList
CertList_New(slim_int in_type)
{
	slim_handle h;
	iTCertList *list;

	if (in_type != SLIM_CERTLIST_TYPE_SERVER &&
		in_type != SLIM_CERTLIST_TYPE_CLIENT &&
		in_type != SLIM_CERTLIST_TYPE_BROWSER) {
		SLIM_ASSERT(slim_false);
		return slim_nil;
	}

	SLIM_FROM_PUSH(SLIM_SSL_FROM_SSL);

	h = slim_handle_alloc(sizeof(iTCertList));
	if (!h) {
		SLIM_FROM_POP();
		return slim_nil;
	}

	list = slim_handle_lock(h);

	if (!TSpecArray_Initialize(&list->fBase, sizeof(TCertListItem))) {
		slim_handle_unlock(h);
		slim_handle_free(h);
		SLIM_FROM_POP();
		return slim_nil;
	}

	list->fType = in_type;
	list->fManager = slim_nil;

	slim_handle_unlock(h);

	SLIM_FROM_POP();

	return (TCertList)h;
}

SLIM_API TCertList
TCertList_Clone(TCertList self)
{
	TCertList clone;
	iTCertList *iself, *iclone;
	slim_int i, length;
	TCertListItem src_item, dst_item;

	if (TCertList_Type(self) == SLIM_CERTLIST_TYPE_BROWSER) {
		SLIM_ASSERT(slim_false);
		return slim_nil;
	}

	clone = CertList_New(TCertList_Type(self));
	if (!clone)
		return slim_nil;

	length = TCertList_Length(self);
	for (i = 0; i < length; ++i) {
		TCertList_GetItem(self, i, &src_item);
		if (!slim_cert_list_cpy_item(&src_item, &dst_item))
			goto err;
		if (TCertList_Append(clone, &dst_item) < 0) {
			if ((dst_item.fFlag & SLIM_CERTLIST_FLAG_HANDLE) != 0)
				slim_handle_free(dst_item.u.Hdl.fHdl);
			goto err;
		}
	}

	iself = TCertList_Locate(self);
	iclone = TCertList_Locate(clone);
	iclone->fManager = iself->fManager;
	TCertList_Unlocate(clone);
	TCertList_Unlocate(self);

	return clone;

err:
	TCertList_Delete(clone);
	return slim_nil;
}

SLIM_API void
TCertList_Delete(TCertList self)
{
	iTCertList *list;

	list = slim_handle_locate((slim_handle)self);
	iTCertList_MakeEmpty(list);
	TSpecArray_Finalize(&list->fBase);
	slim_handle_unlocate((slim_handle)self);

	slim_handle_free((slim_handle)self);
}

SLIM_API slim_int
TCertList_Length(TCertList self)
{
	slim_int len;
	iTCertList *list;
	
	list = TCertList_Locate(self);
	len = TSpecArray_Length(&list->fBase);
	TCertList_Unlocate(self);

	return len;
}

SLIM_API slim_int
TCertList_Type(TCertList self)
{
	slim_int type;
	iTCertList *list;

	list = TCertList_Locate(self);
	type = list->fType;
	TCertList_Unlocate(self);

	return type;
}

SLIM_API slim_int
TCertList_Flag(TCertList self, slim_int in_index)
{
	iTCertList *list;
	TCertListItem *item;
	slim_int flag;

	list = TCertList_Locate(self);
	item = TSpecArray_LocateItem(&list->fBase, in_index);
	flag = item->fFlag;
	TSpecArray_UnlocateItem(&list->fBase, in_index);
	TCertList_Unlocate(self);

	return flag;
}

SLIM_API slim_int
TCertList_RecFlag(TCertList self, slim_int in_index)
{
	slim_int result, flag;
	iTCertList *list;
	TCertListItem *item;
	TCertStoreItem store_item;

	if (TCertList_Type(self) != SLIM_CERTLIST_TYPE_BROWSER || 
		in_index < 0 || in_index >= TCertList_Length(self)) {
		SLIM_ASSERT(slim_false);
		return SLIM_FLAG_NONE;	/* Ugh!: */
	}

	flag = SLIM_FLAG_NONE;

	list = TCertList_Lock(self);
	item = TSpecArray_LockItem(&list->fBase, in_index);
	SLIM_ASSERT(list->fManager != slim_nil);
	if (list->fManager != slim_nil) {
		result = TCertDBManager_OpenItem(list->fManager, item->u.Rec.fStoreType, item->u.Rec.fID, &store_item);
		if (result == SLIM_E_OK) {
			flag = store_item.fFlag;
			TCertDBManager_CloseItem(list->fManager, item->u.Rec.fStoreType, item->u.Rec.fID, &store_item);
		}
	}
	TSpecArray_UnlockItem(&list->fBase, in_index);
	TCertList_Unlock(self);

	return flag;
}

SLIM_API void
TCertList_SetRecFlag(TCertList self, slim_int in_index, slim_int in_flag, slim_bool in_on)
{
	iTCertList *list;
	TCertListItem *item;

	if (TCertList_Type(self) != SLIM_CERTLIST_TYPE_BROWSER || 
		in_index < 0 || in_index >= TCertList_Length(self)) {
		SLIM_ASSERT(slim_false);
		return;
	}

	list = TCertList_Lock(self);
	SLIM_ASSERT(list->fManager != slim_nil);
	if (list->fManager != slim_nil) {
		item = TSpecArray_LockItem(&list->fBase, in_index);
		TCertDBManager_SetRecFlag(list->fManager, item->u.Rec.fStoreType, item->u.Rec.fID, in_flag, in_on);
		TSpecArray_UnlockItem(&list->fBase, in_index);
	}
	TCertList_Unlock(self);
}

slim_int
TCertList_VerificationResults(TCertList self, slim_int in_index)
{
	iTCertList *list;
	TCertListItem *item;
	slim_int verification_results;

	list = TCertList_Locate(self);
	item = TSpecArray_LocateItem(&list->fBase, in_index);
	verification_results = item->fVerificationResults;
	TSpecArray_UnlocateItem(&list->fBase, in_index);
	TCertList_Unlocate(self);

	return verification_results;
}

void
TCertList_SetVerificationResults(TCertList self, slim_int in_index, slim_int in_results)
{
	iTCertList *list;
	TCertListItem *item;

	list = TCertList_Locate(self);
	item = TSpecArray_LocateItem(&list->fBase, in_index);
	item->fVerificationResults |= in_results;
	TSpecArray_UnlocateItem(&list->fBase, in_index);
	TCertList_Unlocate(self);
}

void
TCertList_GetItem(TCertList self, slim_int in_index, TCertListItem *out_item)
{
	iTCertList *list;

	list = TCertList_Locate(self);
	TSpecArray_GetItem(&list->fBase, in_index, out_item);
	TCertList_Unlocate(self);
}

void
TCertList_SetItem(TCertList self, slim_int in_index, TCertListItem *in_item)
{
	iTCertList *list;

	list = TCertList_Locate(self);
	TSpecArray_SetItem(&list->fBase, in_index, in_item);
	TCertList_Unlocate(self);
}

slim_int
TCertList_Append(TCertList self, TCertListItem *in_item)
{
	TCertListItem item;
	slim_int index, length;

	length = TCertList_Length(self);
	for (index = 0; index < length; ++index) {
		TCertList_GetItem(self, index, &item);
		if (item.fFlag & SLIM_CERTLIST_FLAG_DELETED)
			break;
	}

	if (index == length) {
		iTCertList *list;

		list = TCertList_Lock(self);
		index = TSpecArray_Append(&list->fBase, in_item);
		TCertList_Unlock(self);
	}
	else
		TCertList_SetItem(self, index, in_item);

	return index;
}

slim_int
TCertList_AppendSS(TCertList self, slim_byte *in_der_cert, slim_int in_der_len, slim_int in_flag)
{
	slim_int index;
	TCertListItem item;

	SLIM_FROM_PUSH(SLIM_SSL_FROM_SSL);

	item.u.Hdl.fHdl = slim_handle_alloc(in_der_len);
	if (!item.u.Hdl.fHdl) {
		SLIM_FROM_POP();
		return -1;
	}

	item.fFlag = in_flag | SLIM_CERTLIST_FLAG_HANDLE;
	item.fVerificationResults = SLIM_CERT_E_OK;
	slim_memcpy(slim_handle_locate(item.u.Hdl.fHdl), in_der_cert, in_der_len);
	slim_handle_unlocate(item.u.Hdl.fHdl);
	item.u.Hdl.fLen = in_der_len;

	index = TCertList_Append(self, &item);
	if (index < 0)
		slim_handle_free(item.u.Hdl.fHdl);

	SLIM_FROM_POP();
	return index;
}

/*
	Return Value:
		SLIM_CERT_E_OK
		SLIM_CERT_E_DECODE
		SLIM_CERT_E_NOMEM
		SLIM_CERT_E_DB
*/
SLIM_API slim_int
TCertList_BeginDecode(TCertList self, slim_int in_index, TCert **out_cert)
{
	slim_bool alloc_store_item;
	slim_int result;
	iTCertList *iself;
	TCertListItem item;
	TCert *cert;

	if (out_cert == slim_nil) {
		SLIM_ASSERT(slim_false);
		return SLIM_CERT_E_DECODE;
	}
		
	*out_cert = slim_nil;

	if (in_index < 0 || in_index >= TCertList_Length(self)) {
		SLIM_ASSERT(slim_false);
		return SLIM_CERT_E_DECODE;
	}

	TCertList_GetItem(self, in_index, &item);
	if ((item.fFlag & SLIM_CERTLIST_FLAG_DELETED) != 0)
		return SLIM_CERT_E_DECODE;

	alloc_store_item = ((item.fFlag & SLIM_CERTLIST_FLAG_HANDLE) == 0);

	SLIM_FROM_PUSH(SLIM_SSL_FROM_SSL);
	cert = Cert_NewX(alloc_store_item);
	SLIM_FROM_POP();
	if (cert == slim_nil)
		return SLIM_CERT_E_NOMEM;

	if (alloc_store_item) {
		iself = TCertList_Lock(self);
		SLIM_ASSERT(iself->fManager != slim_nil);
		if (iself->fManager == slim_nil) {
			result = SLIM_CERT_E_DB;
		} else {
			result = TCertDBManager_OpenItem(iself->fManager, item.u.Rec.fStoreType, item.u.Rec.fID, cert->fStoreItem);
			if (result != SLIM_E_OK) {
				result = (result == SLIM_E_NOMEM ? SLIM_CERT_E_NOMEM : SLIM_CERT_E_DB);
			} else {
				result = TCert_Decode(cert, cert->fStoreItem->fData, cert->fStoreItem->fDataLen);
				if (result != SLIM_CERT_E_OK)
					TCertDBManager_CloseItem(iself->fManager, item.u.Rec.fStoreType, item.u.Rec.fID, cert->fStoreItem);
			}
		}
		TCertList_Unlock(self);
	} else {
		result = TCert_Decode(cert, slim_handle_lock(item.u.Hdl.fHdl), item.u.Hdl.fLen);
		if (result != SLIM_CERT_E_OK)
			slim_handle_unlock(item.u.Hdl.fHdl);
	}

	if (result != SLIM_CERT_E_OK) {
		TCert_Delete(cert);
		return result;
	}

	cert->fListIndex = in_index;
	*out_cert = cert;

	return SLIM_CERT_E_OK;
}

/*
	Return Value:
		None
*/
SLIM_API void
TCertList_EndDecode(TCertList self, TCert *in_cert)
{
	iTCertList *list;
	TCertListItem *item;

	list = TCertList_Lock(self);
	item = TSpecArray_LockItem(&list->fBase, in_cert->fListIndex);
	if ((item->fFlag & SLIM_CERTLIST_FLAG_HANDLE) != 0) {
		slim_handle_unlock(item->u.Hdl.fHdl);
	} else {
		SLIM_ASSERT(list->fManager != slim_nil);
		TCertDBManager_CloseItem(list->fManager, item->u.Rec.fStoreType, item->u.Rec.fID, in_cert->fStoreItem);
	}
	TSpecArray_UnlockItem(&list->fBase, in_cert->fListIndex);
	TCertList_Unlock(self);

	TCert_Delete(in_cert);
}

/*
	Verify certificates

	Return Value:
		SLIM_CERT_E_XXX
*/
slim_int
TCertList_Verify(TCertList self, slim_int in_check_flags, 
				 slim_char *in_server_name, slim_time *in_time, TCertDBManager *in_mgr)
{
	slim_int len;
	slim_int rec_flag;
	slim_int i;
	slim_int result;
	TCert *subject, *issuer;

	slim_int total = SLIM_CERT_E_OK;

	len = TCertList_Length(self);
	rec_flag = (TCertList_Type(self) == SLIM_CERTLIST_TYPE_SERVER ? SLIM_CDBREC_FLAG_TRUST_FOR_SERVER : SLIM_CDBREC_FLAG_TRUST_FOR_CLIENT);

	SLIM_ASSERT(len > 0);
	SLIM_ASSERT(TCertList_Type(self) == SLIM_CERTLIST_TYPE_SERVER || 
				TCertList_Type(self) == SLIM_CERTLIST_TYPE_CLIENT);

	if (TCertList_BeginDecode(self, 0, &subject) != SLIM_CERT_E_OK)
		return SLIM_CERT_E_DECODE;

	/* Verify a certificate using the next certificate until reaching the root certificate. */
	for (i = 0; i+1 < len; ++i) {
		if (TCertList_BeginDecode(self, i+1, &issuer) != SLIM_CERT_E_OK) {
			TCertList_EndDecode(self, subject);
			return (total | SLIM_CERT_E_DECODE);
		}

		result = TCert_Verify(subject, issuer, in_check_flags);
		result |= TCert_Check(subject, rec_flag, in_check_flags, i, in_server_name, in_time, in_mgr); /* depth = index */

		TCertList_EndDecode(self, subject);
		TCertList_SetVerificationResults(self, i, result);
		subject = issuer;
		total |= TCertList_VerificationResults(self, i);
	}

	result = TCert_Check(subject, rec_flag, in_check_flags, i, in_server_name, in_time, in_mgr);
	if (TCert_IsRoot(subject))
		result |= TCert_Verify(subject, subject, SLIM_CERT_CHECK_NONE);
	TCertList_EndDecode(self, subject);
	TCertList_SetVerificationResults(self, i, result);

	return (total | TCertList_VerificationResults(self, i));
}

/*
	Return Value:
		>= 0
		== -1
*/
SLIM_API slim_int
TCertList_Find(TCertList self, TCertListFindInfo *in_info)
{
	slim_opaque id;
	slim_int result, store_type;
	iTCertList *list;
	TCertFindInfo info;

	SLIM_OPAQUE_UNINITIALIZE(id);
	SLIM_INT_UNINITIALIZE(store_type);

	if (TCertList_Type(self) != SLIM_CERTLIST_TYPE_BROWSER) {
		SLIM_ASSERT(slim_false);
		return -1;
	}

	switch (in_info->fKeyType) {
	case SLIM_CERT_KEYTYPE_NAME:
		if (in_info->fKey.uName == slim_nil) {
			SLIM_ASSERT(slim_false);
			return -1;
		}
		info.fFrom = SLIM_CERT_TYPEFLAG_ALL;
		break;
	case SLIM_CERT_KEYTYPE_ISSUER:
	case SLIM_CERT_KEYTYPE_SUBJECT:
		if (in_info->fKey.uDN == slim_nil || 
			in_info->fKey.uDN->fData == slim_nil || in_info->fKey.uDN->fLen <= 0) {
			SLIM_ASSERT(slim_false);
			return -1;
		}
		info.fFrom = SLIM_CERT_TYPEFLAG_CERT;
		break;
	case SLIM_CERT_KEYTYPE_CERT:
		if (in_info->fKey.uCert == slim_nil) {
			SLIM_ASSERT(slim_false);
			return -1;
		}
		info.fFrom = SLIM_CERT_TYPEFLAG_CERT;
		break;
	case SLIM_CERT_KEYTYPE_DERCERT:
		if (in_info->fKey.uDER.fPtr == slim_nil || in_info->fKey.uDER.fLen <= 0) {
			SLIM_ASSERT(slim_false);
			return -1;
		}
		info.fFrom = SLIM_CERT_TYPEFLAG_CERT;
		break;
	case SLIM_CERT_KEYTYPE_CRL:
		if (in_info->fKey.uCRL == slim_nil) {
			SLIM_ASSERT(slim_false);
			return -1;
		}
		info.fFrom = SLIM_CERT_TYPEFLAG_CRL;
		break;
	case SLIM_CERT_KEYTYPE_DERCRL:
		if (in_info->fKey.uDER.fPtr == slim_nil || in_info->fKey.uDER.fLen <= 0) {
			SLIM_ASSERT(slim_false);
			return -1;
		}
		info.fFrom = SLIM_CERT_TYPEFLAG_CRL;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return -1;
	}

	info.fKeyType = in_info->fKeyType;
	info.fKey = in_info->fKey;

	list = TCertList_Lock(self);
	SLIM_ASSERT(list->fManager != slim_nil);
	if (list->fManager != slim_nil)
		result = TCertDBManager_Find(list->fManager, &info, &store_type, &id);
	else
		result = SLIM_E_GENERIC;
	TCertList_Unlock(self);
	if (result != SLIM_E_OK)
		return -1;

	return TCertList_RecToIndex(self, store_type, id);
}

/*
	>= 0						index of list
	SLIM_CERTLIST_E_NOMEM		no memory
	SLIM_CERTLIST_E_DECODE		decode error
	SLIM_CERTLIST_E_FULL		db full
	SLIM_CERTLIST_E_SAME		same data
	SLIM_CERTLIST_E_GENERIC		generic error
*/
static slim_int
TCertList_Import(TCertList self, TCertListImportInfo *in_info, slim_bool in_over_write)
{
	slim_int old_store_type;
	slim_opaque id, old_id;
	slim_int result;
	TCertDBManager *mgr;
	iTCertList *list;
	TCertListItem item;

	if (TCertList_Type(self) != SLIM_CERTLIST_TYPE_BROWSER || 
		in_info == slim_nil || in_info->fDERCert == slim_nil || in_info->fDERCertLen <= 0) {
		SLIM_ASSERT(slim_false);
		return SLIM_CERTLIST_E_GENERIC;
	}

	list = TCertList_Locate(self);
	mgr = list->fManager;
	TCertList_Unlocate(self);

	SLIM_ASSERT(mgr != slim_nil);
	if (mgr == slim_nil)
		return SLIM_CERTLIST_E_GENERIC;

	old_store_type = SLIM_CERT_STORE_TYPE_NONE;

	/* import */
	result = TCertDBManager_Import(mgr, in_info, in_over_write, &id, &old_store_type, &old_id);

	switch (result) {
	case SLIM_E_OK:
		item.fFlag = (SLIM_CERTLIST_FLAG_BROWSER | in_info->fCertType);
		item.fVerificationResults = SLIM_CERT_E_OK;
		item.u.Rec.fStoreType = in_info->fStoreType;
		item.u.Rec.fID = id;
		if (in_over_write && old_store_type != SLIM_CERT_STORE_TYPE_NONE) {
			/*
			 * find item whose id is equal to old_id, 
			 * and overwrite it.
			 */
			result = TCertList_RecToIndex(self, old_store_type, old_id);
			SLIM_ASSERT(result >= 0);
			TCertList_SetItem(self, result, &item);
		} else {
			/* append new item to list */
			result = TCertList_Append(self, &item);
			if (result < 0) {
				/* fail to append */
				TCertDBManager_Remove(mgr, in_info->fStoreType, id);
				result = SLIM_CERTLIST_E_NOMEM;
			}
		}
		break;
	case SLIM_E_NOMEM:
		result = SLIM_CERTLIST_E_NOMEM;
		break;
	case SLIM_CERTSTORE_E_SAME:
		if (in_over_write)
			result = TCertList_RecToIndex(self, in_info->fStoreType, id);
		else
			result = SLIM_CERTLIST_E_SAME;
		break;
	case SLIM_CERTSTORE_E_FULL:
		result = SLIM_CERTLIST_E_FULL;
		break;
	case SLIM_CERTSTORE_E_DECODE:
		result = SLIM_CERTLIST_E_DECODE;
		break;
	default:
		result = SLIM_CERTLIST_E_GENERIC;
		break;
	}

	return result;
}	

/*
	Return Value:
		same as TCertList_Import()
*/
SLIM_API slim_int
TCertList_ImportCert(TCertList self, TCertListImportInfo *in_info, slim_bool in_over_write)
{
	return TCertList_Import(self, in_info, in_over_write);
}

/*
	Return Value:
		same as TCertList_Import()
*/
SLIM_API slim_int
TCertList_ImportCRL(TCertList self, TCertListImportInfo *in_info, slim_bool in_over_write)
{
	return TCertList_Import(self, in_info, in_over_write);
}

/*
	Return Value:
		!= slim_false
		== slim_false
*/
SLIM_API slim_bool
TCertList_Remove(TCertList self, slim_int in_index)
{
	slim_bool result;
	iTCertList *list;
	TCertListItem *item;

	if (TCertList_Type(self) != SLIM_CERTLIST_TYPE_BROWSER || 
		in_index < 0 || in_index >= TCertList_Length(self)) {
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	result = slim_false;

	list = TCertList_Lock(self);
	item = TSpecArray_LockItem(&list->fBase, in_index);
	if ((item->fFlag & SLIM_CERTLIST_FLAG_DELETED) == 0) {
		/* remove from CertDB */
		result = TCertDBManager_Remove(list->fManager, item->u.Rec.fStoreType, item->u.Rec.fID);
		if (result == SLIM_E_OK || result == SLIM_E_NOTFOUND) {
			result = slim_true;
			item->fFlag = SLIM_CERTLIST_FLAG_DELETED;
		}
	}
	TSpecArray_UnlockItem(&list->fBase, in_index);
	TCertList_Unlock(self);

	return result;
}

/*
	Return Value:
		>= 0
*/
slim_int
TCertList_SerializeSize(TCertList self)
{
	slim_int i, num, len;
	TCertListItem item;

	if (!self)
		return 0;

	if (TCertList_Type(self) == SLIM_CERTLIST_TYPE_BROWSER) {
		SLIM_ASSERT(slim_false);
		return 0;
	}

	num = TCertList_Length(self);
	if (num <= 0)
		return 0;

	len = sizeof(slim_int) * (1 + 3 * num);

	/* count total size of certificates */
	for (i = 0; i < num; ++i) {
		TCertList_GetItem(self, i, &item);
		SLIM_ASSERT((item.fFlag & SLIM_CERTLIST_FLAG_HANDLE) != 0);
		if ((item.fFlag & SLIM_CERTLIST_FLAG_HANDLE) != 0) {
			len += item.u.Hdl.fLen;
		}
	}

	return len;
}

slim_handle
TCertList_Serialize(TCertList self)
{
	slim_int len;
	slim_handle h;

	if (self == slim_nil || TCertList_Type(self) == SLIM_CERTLIST_TYPE_BROWSER) {
		SLIM_ASSERT(slim_false);
		return slim_nil;
	}

	len = TCertList_SerializeSize(self);
	if (len <= 0)
		return slim_nil;

	h = slim_handle_alloc(len);
	if (h) {
		/* do serialize */
		TCertList_DoSerialize(self, (slim_byte *)slim_handle_locate(h));
		slim_handle_unlocate(h);
	}

	return h;
}

slim_bool
TCertList_Deserialize(TCertList self, slim_handle in_handle)
{
	slim_int result;

	if (self == slim_nil || in_handle == slim_nil ||
		TCertList_Type(self) == SLIM_CERTLIST_TYPE_BROWSER) {
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	result = TCertList_DoDeserialize(self, (slim_byte *)slim_handle_lock(in_handle));
	slim_handle_unlock(in_handle);

	return (result > 0 ? slim_true : slim_false);
}

static void
TCertList_SetCertType(TCertList self, slim_int in_index, slim_int in_type)
{
	iTCertList *iself;
	TCertListItem *item;

	SLIM_ENTER(TCertList_SetCertType);

	SLIM_ASSERT(in_index >= 0);

	iself = TCertList_Locate(self);
	item = TSpecArray_LocateItem(&iself->fBase, in_index);
	item->fFlag = (item->fFlag & ~SLIM_CERTLIST_CERTTYPE_MASK) | in_type;
	TSpecArray_UnlocateItem(&iself->fBase, in_index);
	TCertList_Unlocate(self);
}

static void
TCertList_SwapItem(TCertList self, slim_int in_index1, slim_int in_index2)
{
	TCertListItem item1, item2;

	SLIM_ENTER(TCertList_SwapItem);

	if (in_index1 < 0 || in_index2 < 0 || in_index1 == in_index2)
		return;

	TCertList_GetItem(self, in_index1, &item1);
	TCertList_GetItem(self, in_index2, &item2);
	TCertList_SetItem(self, in_index2, &item1);
	TCertList_SetItem(self, in_index1, &item2);
}

static slim_bool
slim_cert_is_same_int(TRSAInt *in_int1, TRSAInt *in_int2)
{
	SLIM_ENTER(slim_cert_is_same_int);

	return (in_int1->fLen == in_int2->fLen && 
			slim_memcmp(in_int1->fPtr, in_int2->fPtr, in_int1->fLen) == 0);
}

static slim_bool
slim_cert_is_key_pair(TRSAPrivateKey *in_prkey, TRSAPublicKey *in_pukey)
{
	SLIM_ENTER(slim_cert_is_key_pair);
	return (slim_cert_is_same_int(&in_prkey->fModulus, &in_pukey->fModulus) &&
			slim_cert_is_same_int(&in_prkey->fPublicExponent, &in_pukey->fExponent));
}

static slim_int
TCertList_FindClientCertByPrivateKey(TCertList self, TRSAPrivateKey *in_prkey)
{
	slim_int i, n;
	TCert *cert;
	slim_bool found;

	SLIM_ENTER(TCertList_FindClientCertByPrivateKey);

	n = TCertList_Length(self);

	/* search the client cert by the private */
	for (i = 0; i < n; ++i) {
		if (TCertList_BeginDecode(self, i, &cert) == SLIM_CERT_E_OK) {
			if (TCert_PeekSignAlgo(cert) != SLIM_BER_OID_ALGO_UNKNOWN)
				found = slim_cert_is_key_pair(in_prkey, &cert->fPublicKey);
			else
				found = slim_false;
			TCertList_EndDecode(self, cert);
			if (found)
				break;
		}
	}

	if (i >= n) {
		/* not found */
		i = -1;
	}

	return i;
}

#define TCert_IsIssuer(self, cert)	(TCertDN_IsSame(&(self)->fSubject, &(cert)->fIssuer))

static slim_int
TCertList_FindIssuer(TCertList self, slim_int in_index)
{
	slim_int i, n;
	slim_bool found;
	TCert *cert, *issuer;

	SLIM_ENTER(TCertList_FindIssuer);

	if (TCertList_BeginDecode(self, in_index, &cert) == SLIM_CERT_E_OK) {
		n = TCertList_Length(self);
		for (i = in_index + 1; i < n; ++i) {
			if (TCertList_BeginDecode(self, i, &issuer) == SLIM_CERT_E_OK) {
				found = TCert_IsIssuer(issuer, cert);
				TCertList_EndDecode(self, issuer);
				if (found)
					break;
			}
		}
		TCertList_EndDecode(self, cert);
		if (i >= n)
			i = -1;
	} else {
		i = -1;
	}

	return i;
}

static void
TCertList_NormalizePath(TCertList self, slim_int in_len)
{
	/* remove unused entries */

	slim_int n;
	iTCertList *iself;
	TCertListItem *item;

	SLIM_ENTER(TCertList_NormalizePath);

	iself = TCertList_Locate(self);
	n = TSpecArray_Length(&iself->fBase);
	while (--n >= in_len) {
		item = TSpecArray_LocateItem(&iself->fBase, n);
		slim_handle_free(item->u.Hdl.fHdl);
		TSpecArray_UnlocateItem(&iself->fBase, n);
		TSpecArray_RemoveLast(&iself->fBase);
	}
	TCertList_Unlocate(self);
}

/* locate-safe = NO */
slim_bool
TCertList_ConstructChain(TCertList self, TRSAPrivateKey *in_prkey)
{
	/*
		cosntruct "one" cert chain
		including a client cert indentified by in_prkey. 
		unused certs included in TCertList is removed by Normalize(). 
	*/

	slim_int index, i, n;

	SLIM_ENTER(TCertList_ConstructPath);

	index = TCertList_FindClientCertByPrivateKey(self, in_prkey);
	if (index < 0) {
		/* no client cert exists in pfx */
		return slim_false;
	}

	/* Ugh!: swap */
	TCertList_SwapItem(self, 0, index);
	TCertList_SetCertType(self, 0, SLIM_CERT_TYPE_CLIENT);

	n = TCertList_Length(self);

	for (i = 0; i < n; ++i) {
		if (TCertList_CertType(self, i) == SLIM_CERT_TYPE_ROOT) {
			++i;
			break;
		}

		index = TCertList_FindIssuer(self, i);
		if (index < 0) {
			++i;
			break;
		}

		/* Ugh!: swap */
		TCertList_SwapItem(self, i + 1, index);
	}

	TCertList_NormalizePath(self, i);

	return slim_true;
}

slim_bool
TCertList_EqualServerCert(TCertList self, TCertList in_list)
{
	slim_bool same;
	slim_int i, n;
	slim_byte *p1, *p2;
	TCertListItem item1, item2;

	if (TCertList_Type(self) != SLIM_CERTLIST_TYPE_SERVER ||
		TCertList_Type(in_list) != SLIM_CERTLIST_TYPE_SERVER) {
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	if (TCertList_Length(self) != TCertList_Length(in_list)) {
		return slim_false;
	}

	n = TCertList_Length(self);
	for (i = 0; i < n; i++) {
		TCertList_GetItem(self, i, &item1);
		TCertList_GetItem(in_list, i, &item2);

		if ((item1.fFlag & (SLIM_CERTLIST_FLAG_DELETED|SLIM_CERTLIST_FLAG_HANDLE)) != SLIM_CERTLIST_FLAG_HANDLE ||
			(item2.fFlag & (SLIM_CERTLIST_FLAG_DELETED|SLIM_CERTLIST_FLAG_HANDLE)) != SLIM_CERTLIST_FLAG_HANDLE ||
			item1.fFlag != item2.fFlag) {
			return slim_false;
		}

		if (item1.u.Hdl.fLen != item2.u.Hdl.fLen) {
			return slim_false;
		}

		p1 = slim_handle_locate(item1.u.Hdl.fHdl);
		p2 = slim_handle_locate(item2.u.Hdl.fHdl);
		same = (slim_memcmp(p1, p2, item1.u.Hdl.fLen) == 0);
		slim_handle_unlocate(item2.u.Hdl.fHdl);
		slim_handle_unlocate(item1.u.Hdl.fHdl);
		if (!same) {
			return slim_false;
		}
	}

	return slim_true;
}

/**
 * Creates a name string of a certificate contained in a certificate list object.
 *
 * @param[in] self is a pointer to the certificate list object.
 * @param[in] in_index is an index of the certificate in the list.
 * @param[out] out_name is a pointer to the string object for storing the name.
 *
 * @retval SLIM_E_OK Successful.
 * @retval SLIM_E_NOMEM Memory error.
 * @retval SLIM_E_INVAL Invalid arguments.
 * @retval SLIM_E_NOTFOUND No name.
 * @retval SLIM_E_GENERIC Other error.
 */
SLIM_API slim_int
TCertList_MakeCertName(TCertList self, slim_int in_index, TString *out_name)
{
	slim_int result;
	iTCertList *iself;
	TCertDBManager *manager;
	TCertListItem list_item;
	TCertStoreItem store_item;

	if (out_name != slim_nil) {
		*out_name = slim_nil;
	}

	if (in_index < 0 || TCertList_Length(self) <= in_index) {
		return SLIM_E_INVAL;
	}

	TCertList_GetItem(self, in_index, &list_item);
	if ((list_item.fFlag & SLIM_CERTLIST_FLAG_DELETED) == SLIM_CERTLIST_FLAG_DELETED) {
		return SLIM_E_INVAL;
	}

	if ((list_item.fFlag & SLIM_CERTLIST_FLAG_HANDLE) == SLIM_CERTLIST_FLAG_HANDLE) {
		return SLIM_E_INVAL;
	}

	iself = TCertList_Locate(self);
	manager = iself->fManager;
	TCertList_Unlocate(self);

	if (manager == slim_nil) {
		return SLIM_E_GENERIC;
	}

	result = TCertDBManager_OpenItem(
		manager, list_item.u.Rec.fStoreType, list_item.u.Rec.fID, &store_item);
	if (result == SLIM_E_OK) {
		if (store_item.fName == slim_nil || store_item.fNameLen <= 0) {
			result = SLIM_E_NOTFOUND;
		} else if (out_name != slim_nil) {
			*out_name = String_NewSS(store_item.fName, store_item.fNameLen);
			if (*out_name == slim_nil) {
				result = SLIM_E_NOMEM;
			}
		}
		TCertDBManager_CloseItem(
			manager, list_item.u.Rec.fStoreType, list_item.u.Rec.fID, &store_item);
	} else if (result == SLIM_E_NOTFOUND) {
		result = SLIM_E_GENERIC;
	}

	return result;
}


/*=====================
	Client Cert List
 =====================*/

/*----------
	Local
 ----------*/

#define TClientCertList_Lock(self)		(iTClientCertList *)slim_handle_lock(((slim_handle)(self)))
#define TClientCertList_Unlock(self)	slim_handle_unlock(((slim_handle)(self)))
#define TClientCertList_Locate(self)	(iTClientCertList *)slim_handle_locate(((slim_handle)(self)))
#define TClientCertList_Unlocate(self)	slim_handle_unlocate(((slim_handle)(self)))

static void
iTClientCertList_MakeEmpty(iTClientCertList *self)
{
	slim_int i, length;
	TClientCertListItem *item;

	length = TSpecArray_Length(&self->fBase);
	for (i = 0; i < length; ++i) {
		item = TSpecArray_LocateItem(&self->fBase, i);
		if (item->fCertPath)
			TCertList_Delete(item->fCertPath);
		TSpecArray_UnlocateItem(&self->fBase, i);
	}
	TSpecArray_MakeEmpty(&self->fBase);
}


/*--------
	API
 --------*/

TClientCertList
ClientCertList_New(void)
{
	slim_bool ok;
	slim_handle h;
	iTClientCertList *list;

	SLIM_FROM_PUSH(SLIM_SSL_FROM_SSL);
	h = slim_handle_alloc(sizeof(iTClientCertList));
	if (!h) {
		SLIM_FROM_POP();
		return slim_nil;
	}

	list = slim_handle_lock(h);
	ok = TSpecArray_Initialize(&list->fBase, sizeof(TClientCertListItem));
	slim_handle_unlock(h);
	SLIM_FROM_POP();

	if (ok) {
		return (TClientCertList)h;
	} else {
		slim_handle_free(h);
		return slim_nil;
	}
}

SLIM_API TClientCertList
TClientCertList_Clone(TClientCertList self)
{
	slim_int i, length;
	TClientCertList clone;
	TClientCertListItem item;

	clone = ClientCertList_New();
	if (!clone)
		return slim_nil;

	length = TClientCertList_Length(self);
	for (i = 0; i < length; ++i) {
		item.fCertPath = TCertList_Clone(TClientCertList_CertPath(self, i));
		if (item.fCertPath == slim_nil) {
			TClientCertList_Delete(clone);
			return slim_nil;
		}

		item.fVerificationResults = TClientCertList_VerificationResults(self, i);

		if (TClientCertList_Append(clone, &item) < 0) {
			TCertList_Delete(item.fCertPath);
			TClientCertList_Delete(clone);
			return slim_nil;
		}
	}

	return clone;
}

SLIM_API void
TClientCertList_Delete(TClientCertList self)
{
	iTClientCertList *list;

	list = slim_handle_locate((slim_handle)self);
	iTClientCertList_MakeEmpty(list);
	TSpecArray_Finalize(&list->fBase);
	slim_handle_unlocate((slim_handle)self);

	slim_handle_free((slim_handle)self);
}

SLIM_API slim_int
TClientCertList_Length(TClientCertList self)
{
	iTClientCertList *list;
	slim_int length;

	list = TClientCertList_Locate(self);
	length = TSpecArray_Length(&list->fBase);
	TClientCertList_Unlocate(self);

	return length;
}

slim_int
TClientCertList_Append(TClientCertList self, TClientCertListItem *in_item)
{
	iTClientCertList *list;
	slim_int result;

	list = TClientCertList_Lock(self);
	result = TSpecArray_Append(&list->fBase, in_item);
	TClientCertList_Unlock(self);

	return result;
}

void
TClientCertList_VerifyAll(TClientCertList self, slim_int in_check_flags, slim_time *in_time, TCertDBManager *in_mgr)
{
	slim_int i, length, check_flags;
	iTClientCertList *list;
	TClientCertListItem *item;

	length = TClientCertList_Length(self);
	list = TClientCertList_Lock(self);
	check_flags = in_check_flags | SLIM_CERT_NO_CHECK_SERVER_CN;
	for (i = 0; i < length; ++i) {
		item = TSpecArray_LockItem(&list->fBase, i);
		item->fVerificationResults = TCertList_Verify(item->fCertPath, check_flags, slim_nil, in_time, in_mgr);
		TSpecArray_UnlockItem(&list->fBase, i);
	}
	TClientCertList_Unlock(self);
}

SLIM_API slim_int
TClientCertList_VerificationResults(TClientCertList self, slim_int in_index)
{
	iTClientCertList *list;
	TClientCertListItem *item;
	slim_int verification_results;

	list = TClientCertList_Locate(self);
	item = TSpecArray_LocateItem(&list->fBase, in_index);
	verification_results = item->fVerificationResults;
	TSpecArray_UnlocateItem(&list->fBase, in_index);
	TClientCertList_Unlocate(self);

	return verification_results;
}

SLIM_API TCertList
TClientCertList_CertPath(TClientCertList self, slim_int in_index)
{
	iTClientCertList *list;
	TClientCertListItem *item;
	TCertList cert_path;

	list = TClientCertList_Locate(self);
	if (0 <= in_index && in_index < TSpecArray_Length(&list->fBase)) {
		item = TSpecArray_LocateItem(&list->fBase, in_index);
		cert_path = item->fCertPath;
		TSpecArray_UnlocateItem(&list->fBase, in_index);
	} else {
		cert_path = slim_nil;
	}
	TClientCertList_Unlocate(self);

	return cert_path;
}

void
TClientCertList_SetCertPath(TClientCertList self, slim_int in_index, TCertList in_cert_path)
{
	iTClientCertList *list;
	TClientCertListItem *item;

	list = TClientCertList_Locate(self);
	item = TSpecArray_LocateItem(&list->fBase, in_index);
	item->fCertPath = in_cert_path;
	TSpecArray_UnlocateItem(&list->fBase, in_index);
	TClientCertList_Unlocate(self);
}

slim_int
TClientCertList_SerializeSize(TClientCertList self)
{
	slim_int i, n, size;
	TCertList path;

	if (self == slim_nil)
		return 0;

	n = TClientCertList_Length(self);
	if (n <= 0)
		return 0;

	size = sizeof(slim_int) * (1 + n);

	for (i = 0; i < n; ++i) {
		path = TClientCertList_CertPath(self, i);
		if (path == slim_nil) {
			SLIM_ASSERT(slim_false);
			return 0;
		}
		size += TCertList_SerializeSize(path);
	}

	return size;
}

slim_handle
TClientCertList_Serialize(TClientCertList self)
{
	slim_int i, n, len;
	slim_int *num_ptr, *veri_ptr;
	slim_byte *dest_ptr;
	slim_handle h;
	iTClientCertList *iself;
	TClientCertListItem *item;

	if (self == slim_nil)
		return slim_nil;

	len = TClientCertList_SerializeSize(self);
	if (len <= 0)
		return slim_nil;

	h = slim_handle_alloc(len);
	if (h == slim_nil)
		return slim_nil;

	n = TClientCertList_Length(self);

	iself = TClientCertList_Locate(self);

	num_ptr = (slim_int *)slim_handle_locate(h);
	veri_ptr = num_ptr + 1;
	dest_ptr = (slim_byte *)&veri_ptr[n];

	*num_ptr = n;
	for (i = 0; i < n; ++i) {
		item = TSpecArray_LocateItem(&iself->fBase, i);
		veri_ptr[i] = item->fVerificationResults;
		dest_ptr += TCertList_DoSerialize(item->fCertPath, dest_ptr);
		TSpecArray_UnlocateItem(&iself->fBase, i);
	}

	slim_handle_unlocate(h);
	TClientCertList_Unlocate(self);

	return h;
}

slim_bool
TClientCertList_Deserialize(TClientCertList self, slim_handle in_handle)
{
	slim_int i, n, ofs;
	slim_int *num_ptr, *veri_ptr;
	slim_byte *ptr;
	TCertList path;
	TClientCertListItem item;

	SLIM_ENTER(TClientCertList_Deserialize);

	num_ptr = (slim_int *)slim_handle_lock(in_handle);
	n = *num_ptr;

	veri_ptr = num_ptr + 1;
	ptr = (slim_byte *)&veri_ptr[n];

	for (i = 0; i < n; ++i) {
		path = CertList_New(SLIM_CERTLIST_TYPE_CLIENT);
		if (path == slim_nil)
			break;
		item.fCertPath = path;
		item.fVerificationResults = veri_ptr[i];
		ofs = TCertList_DoDeserialize(path, ptr);
		if (ofs <= 0 || TClientCertList_Append(self, &item) < 0) {
			TCertList_Delete(path);
			break;
		}
		ptr += ofs;
	}

	slim_handle_unlock(in_handle);

	return (i < n ? slim_false : slim_true);
}

#endif /* SLIM_CONFIG_USE_SSL */
