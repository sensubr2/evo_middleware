/*
	slim_pkcs12.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_PKCS12

/*--------
	PFX
 --------*/

SLIM_API void
TP12PFX_Initialize(TP12PFX *self)
{
	SLIM_ENTER(TP12PFX_Initialize);

	slim_memset(self, 0, sizeof(*self));
}

SLIM_API void
TP12PFX_Finalize(TP12PFX *self)
{
	SLIM_ENTER(TP12PFX_Finalize);
}

SLIM_API slim_int
TP12PFX_Decode(TP12PFX *self, slim_byte *in_buf, slim_int in_len)
{
	if (ASN1_DecodeObject(SLIM_PKCS12_PFX, in_buf, in_len, self) != SLIM_E_OK)
		return SLIM_PX_E_DECODE;

	return SLIM_E_OK;
}

SLIM_API slim_int
TP12PFX_IntegrityMode(TP12PFX *self)
{
	slim_int mode;

	SLIM_ENTER(TP12PFX_IntegrityMode);

	switch (TASN1Object_ToOIDInfoID(&self->fAuthSafe.fContentType)) {
	case SLIM_A1OID_data:
		/* password integrity mode */
		if (TASN1Object_IsEmpty(&self->fMacData))
			mode = SLIM_P12_NO_INTEGRITY_MODE;
		else
			mode = SLIM_P12_PASSWORD_INTEGRITY_MODE;
		break;
	case SLIM_A1OID_signedData:
		/* public-key integrity mode */
		mode = SLIM_P12_PUBLICKEY_INTEGRITY_MODE;
		break;
	default:
		mode = SLIM_P12_UNSUPPORTED_INTEGRITY_MODE;
		break;
	}

	return mode;
}

SLIM_API slim_int
TP12PFX_Authenticate(TP12PFX *self, TP12AuthSafe *in_auth_safe, slim_byte *in_password, slim_int in_password_len)
{
	slim_byte mac[20], *digest, *salt;
	slim_int err, digest_len, salt_len, iter;

	digest = TASN1Object_Content(&self->fMacData.fMac.fDigest);
	digest_len = TASN1Object_ContentLen(&self->fMacData.fMac.fDigest);
	salt = TASN1Object_Content(&self->fMacData.fMacSalt);
	salt_len = TASN1Object_ContentLen(&self->fMacData.fMacSalt);
	if (TASN1Object_IsEmpty(&self->fMacData.fIterations))
		iter = 1;
	else
		iter = TASN1Object_ToInt(&self->fMacData.fIterations);

	err = slim_pbmac_p12_generate(
			SLIM_CRYPT_MD_ALGO_SHA1, in_password, in_password_len, salt, salt_len, iter, 
			TASN1Object_Entity(in_auth_safe), TASN1Object_EntityLen(in_auth_safe), mac);
	if (err < 0)
		return err;

	if (digest_len != 20 || slim_memcmp(digest, mac, 20) != 0)
		return SLIM_PX_E_AUTHENTICATE;

	return SLIM_E_OK;
}

SLIM_API slim_int
TP12PFX_DecodeAuthSafe(TP12PFX *self, TP12AuthSafe *out_auth_safe)
{
	slim_int err, len;
	slim_byte *buf;
	TP7ContentInfo *content_info;
	TP7Data data;
	TP7SignedData signed_data;

	SLIM_ENTER(TP12PFX_OpenAuthSafe);

	buf = slim_nil;
	len = -1;
	content_info = &self->fAuthSafe;

	if (TP7ContentInfo_IsSignedData(content_info)) {
		err = TP7ContentInfo_DecodeContent(&self->fAuthSafe, &signed_data);
		if (err != SLIM_E_OK)
			return err;
		content_info = &signed_data.fContentInfo;
	}

	if (TP7ContentInfo_IsData(content_info)) {
		err = TP7ContentInfo_DecodeContent(&self->fAuthSafe, &data);
		if (err != SLIM_E_OK)
			return err;
		buf = TASN1Object_Content(&data);
		len = TASN1Object_ContentLen(&data);
	}

	if (buf == slim_nil)
		return SLIM_E_GENERIC;

	if (ASN1_DecodeObject(SLIM_PKCS12_AuthenticatedSafe, buf, len, out_auth_safe) != SLIM_E_OK)
		return SLIM_PX_E_DECODE;

	return SLIM_E_OK;
}


/*---------------------
	AutenticatedSafe
 ---------------------*/

SLIM_API void
TP12AuthSafe_Initialize(TP12AuthSafe *self)
{
}

SLIM_API void
TP12AuthSafe_Finalize(TP12AuthSafe *self)
{
}

#define TP12SafeContents_Decode(self, buf, len) \
	ASN1_DecodeObject(SLIM_PKCS12_SafeContents, (buf), (len), (self));

SLIM_API void
TP12AuthSafeIterator_Initialize(TP12AuthSafeIterator *self, TP12AuthSafe *in_auth_safe)
{
	TASN1Iterator_Initialize(&self->fBase, in_auth_safe);
}

SLIM_API void
TP12AuthSafeIterator_Finalize(TP12AuthSafeIterator *self)
{
	TASN1Iterator_Finalize(&self->fBase);
}

SLIM_API slim_int
TP12AuthSafeIterator_OpenSafeContents(TP12AuthSafeIterator *self, TP7KeyInfo *in_key_info, 
									  TP12SafeContents *out_safe_contents)
{
	slim_byte *content;
	slim_int err, content_len;
	TP7ContentInfo *content_info;

	content_info = &self->fContentInfo;

	err = TASN1Iterator_Next(&self->fBase, content_info);
	if (err != SLIM_E_OK)
		return err;

	err = TP7ContentInfo_OpenContent(content_info, in_key_info, &content, &content_len);
	if (err != SLIM_E_OK)
		return err;

	err = TP12SafeContents_Decode(out_safe_contents, content, content_len);
	if (err != SLIM_E_OK) {
		TP7ContentInfo_CloseContent(content_info, content, content_len);
		return err;
	}

	self->fBuf = content;
	self->fLen = content_len;

	return SLIM_E_OK;
}

SLIM_API void
TP12AuthSafeIterator_CloseSafeContents(TP12AuthSafeIterator *self)
{
	TP7ContentInfo_CloseContent(&self->fContentInfo, self->fBuf, self->fLen);
}


/*-------------
	Safe Bag
 -------------*/

/* private */

static slim_int
PKCS12_KeyBag(slim_byte *in_buf, slim_int in_len, 
			  slim_byte **out_value, slim_int *out_value_len, slim_int *out_value_type)
{
	slim_int err;
	TP12KeyBag key_bag;

	err = ASN1_DecodeObject(SLIM_PKCS12_KeyBag, in_buf, in_len, &key_bag);
	if (err != SLIM_E_OK)
		return SLIM_PX_E_DECODE;

	/* Ugh!: only RSA is supported */
	switch (TASN1Object_ToOIDInfoID(&key_bag.fPrivateKeyAlgorithm.fAlgorithm)) {
	case SLIM_A1OID_rsaEncryption:
		break;
	default:
		return SLIM_PX_E_NOT_IMPLEMENTED;
	}

	*out_value = TASN1Object_Content(&key_bag.fPrivateKey);
	*out_value_len = TASN1Object_ContentLen(&key_bag.fPrivateKey);
	*out_value_type = SLIM_A1OID_rsaEncryption;

	return SLIM_E_OK;
}

static slim_int
TP12SafeBag_OpenKeyBag(TP12SafeBag *self, slim_byte **out_value, slim_int *out_value_len, slim_int *out_value_type)
{
	slim_byte *buf;
	slim_int len;

	buf = TASN1Object_Entity(&self->fBagValue);
	len = TASN1Object_EntityLen(&self->fBagValue);

	return PKCS12_KeyBag(buf, len, out_value, out_value_len, out_value_type);
}

static void
TP12SafeBag_CloseKeyBag(TP12SafeBag *self, slim_byte *in_value, slim_int in_value_len)
{
}

static slim_int
TP12SafeBag_OpenShroudedKeyBag(TP12SafeBag *self, TPKCSKeyInfo *in_key_info, 
							   slim_byte **out_value, slim_int *out_value_len, slim_int *out_value_type)
{
	TPBESInfo *info;
	slim_byte *buf, *salt, *key, *tmp_buf;
	slim_int err, iter, len, salt_len, key_len, key_type;
	TPBESParams params;
	TP12ShroudedKeyBag key_bag;
	TP12PbeParams pbe_params;

	buf = TASN1Object_Entity(&self->fBagValue);
	len = TASN1Object_EntityLen(&self->fBagValue);

	err = ASN1_DecodeObject(SLIM_PKCS12_ShroudedKeyBag, buf, len, &key_bag);
	if (err != SLIM_E_OK)
		return SLIM_PX_E_DECODE;

	info = slim_pbes_lookup_info(TASN1Object_ToOIDInfoID(&key_bag.fEncryptionAlgorithm.fAlgorithm));
	if (info == slim_nil)
		return SLIM_PX_E_UNSUPPORTED_ALGO;

	if (!TASN1Object_IsEmpty(&key_bag.fEncryptionAlgorithm.fParameters)) {
		buf = TASN1Object_Entity(&key_bag.fEncryptionAlgorithm.fParameters);
		len = TASN1Object_EntityLen(&key_bag.fEncryptionAlgorithm.fParameters);
		err = ASN1_DecodeObject(SLIM_PKCS12_PbeParams, buf, len, &pbe_params);
		if (err != SLIM_E_OK)
			return SLIM_PX_E_DECODE;
		salt = TASN1Object_Content(&pbe_params.fSalt);
		salt_len = TASN1Object_ContentLen(&pbe_params.fSalt);
		if (TASN1Object_IsEmpty(&pbe_params.fIterations))
			iter = -1;
		else
			iter = TASN1Object_ToInt(&pbe_params.fIterations);
	} else {
		salt = slim_nil;
		salt_len = 0;
		iter = -1;
	}

	err = slim_pbes_set_params(
			info, slim_false, in_key_info->fData, in_key_info->fSize, salt, salt_len, iter, &params);
	if (err != SLIM_E_OK)
		return err;

	buf = TASN1Object_Content(&key_bag.fEncryptedData);
	len = TASN1Object_ContentLen(&key_bag.fEncryptedData);

	SLIM_FROM_PUSH(SLIM_SSL_FROM_PKCS);
	tmp_buf = slim_memory_alloc(len);
	SLIM_FROM_POP();
	if (tmp_buf == slim_nil)
		return SLIM_E_NOMEM;

	len = slim_pbes_update(&params, buf, len, tmp_buf);
	if (len < 0) {
		slim_memory_free(tmp_buf);
		return len;
	}

	err = PKCS12_KeyBag(tmp_buf, len, &key, &key_len, &key_type);
	if (err != SLIM_E_OK) {
		slim_memory_free(tmp_buf);
		return err;
	}

	SLIM_FROM_PUSH(SLIM_SSL_FROM_PKCS);
	buf = slim_memory_alloc(key_len);
	SLIM_FROM_POP();
	if (buf == slim_nil) {
		err = SLIM_E_NOMEM;
	} else {
		slim_memcpy(buf, key, key_len);
		*out_value = buf;
		*out_value_len = key_len;
		*out_value_type = key_type;
	}

	slim_memory_free(tmp_buf);

	return SLIM_E_OK;
}

static void
TP12SafeBag_CloseShroudedKeyBag(TP12SafeBag *self, slim_byte *in_value, slim_int in_value_len)
{
	slim_memory_free(in_value);
}

static slim_int
TP12SafeBag_OpenCertBag(TP12SafeBag *self, slim_byte **out_value, slim_int *out_value_len, slim_int *out_value_type)
{
	slim_byte *buf;
	slim_int err, len;
	TP12CertBag cert_bag;
	TASN1Object cert;
	TASN1OIDInfo *info;

	buf = TASN1Object_Entity(&self->fBagValue);
	len = TASN1Object_EntityLen(&self->fBagValue);

	err = ASN1_DecodeObject(SLIM_PKCS12_CertBag, buf, len, &cert_bag);
	if (err != SLIM_E_OK)
		return SLIM_PX_E_DECODE;

	info = TASN1Object_ToOIDInfo(&cert_bag.fCertId);
	if (info == slim_nil) {
		SLIM_ASSERT(slim_false);
		return SLIM_PX_E_UNKNOWN_CERT;
	}

	buf = TASN1Object_Entity(&cert_bag.fCertValue);
	len = TASN1Object_EntityLen(&cert_bag.fCertValue);

	err = ASN1_DecodeObject(info->fSchemaID, buf, len, &cert);
	if (err != SLIM_E_OK)
		return SLIM_PX_E_DECODE;

	*out_value = TASN1Object_Content(&cert);
	*out_value_len = TASN1Object_ContentLen(&cert);
	*out_value_type = info->fBase.fID;

	return SLIM_E_OK;
}

static void
TP12SafeBag_CloseCertBag(TP12SafeBag *self, slim_byte *in_value, slim_int in_value_len)
{
}

static slim_int
TP12SafeBag_OpenCRLBag(TP12SafeBag *self, slim_byte **out_value, slim_int *out_value_len, slim_int *out_value_type)
{
	/* Ugh!: not implemented, yet... */
	return SLIM_PX_E_NOT_IMPLEMENTED;
}

static void
TP12SafeBag_CloseCRLBag(TP12SafeBag *self, slim_byte *in_value, slim_int in_value_len)
{
}

static slim_int
TP12SafeBag_OpenSecretBag(TP12SafeBag *self, slim_byte **out_value, slim_int *out_value_len, slim_int *out_value_type)
{
	/* Ugh!: not implemented, yet... */
	return SLIM_PX_E_NOT_IMPLEMENTED;
}

static void
TP12SafeBag_CloseSecretBag(TP12SafeBag *self, slim_byte *in_value, slim_int in_value_len)
{
}

static slim_int
TP12SafeBag_OpenSafeContentsBag(TP12SafeBag *self, slim_byte **out_value, slim_int *out_value_len)
{
	/* Ugh!: not implemented, yet... */
	return SLIM_PX_E_NOT_IMPLEMENTED;
}

static void
TP12SafeBag_CloseSafeContentsBag(TP12SafeBag *self, slim_byte *in_value, slim_int in_value_len)
{
}

/* public */

SLIM_API slim_int
TP12SafeBag_BagId(TP12SafeBag *self)
{
	return TASN1Object_ToOIDInfoID(&self->fBagId);
}

SLIM_API slim_int
TP12SafeBag_OpenBagValue(TP12SafeBag *self, TPKCSKeyInfo *in_key_info, 
						 slim_byte **out_value, slim_int *out_value_len, slim_int *out_value_type)
{
	slim_int err;

	switch (TP12SafeBag_BagId(self)) {
	case SLIM_A1OID_keyBag:
		err = TP12SafeBag_OpenKeyBag(self, out_value, out_value_len, out_value_type);
		break;
	case SLIM_A1OID_pkcs8ShroudedKeyBag:
		err = TP12SafeBag_OpenShroudedKeyBag(self, in_key_info, out_value, out_value_len, out_value_type);
		break;
	case SLIM_A1OID_certBag:
		err = TP12SafeBag_OpenCertBag(self, out_value, out_value_len, out_value_type);
		break;
	case SLIM_A1OID_crlBag:
		err = TP12SafeBag_OpenCRLBag(self, out_value, out_value_len, out_value_type);
		break;
	case SLIM_A1OID_secretBag:
		err = TP12SafeBag_OpenSecretBag(self, out_value, out_value_len, out_value_type);
		break;
	case SLIM_A1OID_safeContentsBag:
		err = TP12SafeBag_OpenSafeContentsBag(self, out_value, out_value_len);
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_GENERIC;
		break;
	}

	return err;
}

SLIM_API void
TP12SafeBag_CloseBagValue(TP12SafeBag *self, slim_byte *in_value, slim_int in_value_len)
{
	switch (TP12SafeBag_BagId(self)) {
	case SLIM_A1OID_keyBag:
		TP12SafeBag_CloseKeyBag(self, in_value, in_value_len);
		break;
	case SLIM_A1OID_pkcs8ShroudedKeyBag:
		TP12SafeBag_CloseShroudedKeyBag(self, in_value, in_value_len);
		break;
	case SLIM_A1OID_certBag:
		TP12SafeBag_CloseCertBag(self, in_value, in_value_len);
		break;
	case SLIM_A1OID_crlBag:
		TP12SafeBag_CloseCRLBag(self, in_value, in_value_len);
		break;
	case SLIM_A1OID_secretBag:
		TP12SafeBag_CloseSecretBag(self, in_value, in_value_len);
		break;
	case SLIM_A1OID_safeContentsBag:
		TP12SafeBag_CloseSafeContentsBag(self, in_value, in_value_len);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

#endif /* SLIM_CONFIG_USE_PKCS12 */
