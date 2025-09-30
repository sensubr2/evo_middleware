/*
	slim_pkcs7.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_PKCS7

/*----------------
	ContentInfo
 ----------------*/

/* private */

/* allocate buffer and decrypt */
static slim_int
TP7EncryptedContentInfo_DecryptContent(TP7EncryptedContentInfo *self, TP7KeyInfo *in_key_info, 
									   slim_byte **out_content, slim_int *out_content_len)
{
	slim_byte *buf, *content;
	slim_int err, algo, len, iter, content_len;
	TPBESInfo *info;
	TPBESParams params;
	TP5PBEParameter pbe_param;

	SLIM_ASSERT(in_key_info != slim_nil);
	SLIM_ASSERT(out_content != slim_nil);
	SLIM_ASSERT(out_content_len != slim_nil);

	algo = TASN1Object_ToOIDInfoID(&self->fContentEncryptionAlgorithm.fAlgorithm);
	info = slim_pbes_lookup_info(algo);
	if (info == slim_nil)
		return SLIM_PX_E_UNSUPPORTED_ALGO;

	if (TASN1Object_IsEmpty(&self->fContentEncryptionAlgorithm.fParameters))
		return SLIM_E_GENERIC;

	buf = TASN1Object_Entity(&self->fContentEncryptionAlgorithm.fParameters);
	len = TASN1Object_EntityLen(&self->fContentEncryptionAlgorithm.fParameters);

	err = ASN1_DecodeObject(ASN1OIDInfo_GetItem(algo)->fSchemaID, buf, len, &pbe_param);
	if (err != SLIM_E_OK)
		return SLIM_PX_E_DECODE;

	buf = TASN1Object_Content(&pbe_param.fSalt);
	len = TASN1Object_ContentLen(&pbe_param.fSalt);
	iter = TASN1Object_ToInt(&pbe_param.fIterationCount);

	err = slim_pbes_set_params(
			info, slim_false, in_key_info->fData, in_key_info->fSize, buf, len, iter, &params);
	if (err != SLIM_E_OK)
		return err;

	buf = TASN1Object_Content(&self->fEncryptedContent);
	len = TASN1Object_ContentLen(&self->fEncryptedContent);

	SLIM_FROM_PUSH(SLIM_SSL_FROM_PKCS);
	content = slim_memory_alloc(len);
	SLIM_FROM_POP();
	if (content == slim_nil)
		return SLIM_E_NOMEM;

	content_len = slim_pbes_update(&params, buf, len, content);
	if (content_len < 0) {
		slim_memory_free(content);
		return content_len;
	}

	*out_content = content;
	*out_content_len = content_len;

	return SLIM_E_OK;
}

#if 0 /* currently not used */
static slim_int
TP7EncryptedData_DecryptContent(TP7EncryptedData *self, TP7KeyInfo *in_key_info, 
								slim_byte **out_content, slim_int *out_content_len)
{
	return TP7EncryptedContentInfo_DecryptContent(
			&self->fEncryptedContentInfo, in_key_info, out_content, out_content_len);
}
#endif

static slim_int
TP7ContentInfo_OpenData(TP7ContentInfo *self, slim_byte **out_content, slim_int *out_content_len)
{
	slim_int err;
	TP7Data data;

	err = TP7ContentInfo_DecodeContent(self, &data);
	if (err != SLIM_E_OK)
		return err;

	*out_content = TASN1Object_Content(&data);
	*out_content_len = TASN1Object_ContentLen(&data);

	return SLIM_E_OK;
}

static void
TP7ContentInfo_CloseData(TP7ContentInfo *self, slim_byte *in_content, slim_int in_content_len)
{
}

static slim_int
TP7ContentInfo_OpenSignedData(TP7ContentInfo *self, slim_byte **out_content, slim_int *out_content_len)
{
	slim_int err;
	TP7SignedData signed_data;

	err = TP7ContentInfo_DecodeContent(self, &signed_data);
	if (err != SLIM_E_OK)
		return err;

	/* Ugh!: nested content is not supported */
	if (!TP7ContentInfo_IsData(&signed_data.fContentInfo))
		return SLIM_E_GENERIC;

	return TP7ContentInfo_OpenData(&signed_data.fContentInfo, out_content, out_content_len);
}

static void
TP7ContentInfo_CloseSignedData(TP7ContentInfo *self, slim_byte *in_content, slim_int in_content_len)
{
}

static slim_int
TP7ContentInfo_OpenEnvelopedData(TP7ContentInfo *self, TP7KeyInfo *in_key_info, 
								 slim_byte **out_content, slim_int *out_content_len)
{
	slim_int err;
	TP7EnvelopedData enveloped_data;

	err = TP7ContentInfo_DecodeContent(self, &enveloped_data);
	if (err != SLIM_E_OK)
		return err;

	/* allocate buffer and decrypt content */

	return SLIM_E_OK;
}

static void
TP7ContentInfo_CloseEnvelopedData(TP7ContentInfo *self, slim_byte *in_content, slim_int in_content_len)
{
	slim_memory_free(in_content);
}

static slim_int
TP7ContentInfo_OpenSignedAndEnvelopedData(TP7ContentInfo *self, TP7KeyInfo *in_key_info, 
										  slim_byte **out_content, slim_int *out_content_len)
{
	slim_int err;
	TP7SignedAndEnvelopedData signed_and_enveloped_data;

	err = TP7ContentInfo_DecodeContent(self, &signed_and_enveloped_data);
	if (err != SLIM_E_OK)
		return err;

	/* allocate buffer and decrypt content */

	return SLIM_E_OK;
}

static void
TP7ContentInfo_CloseSignedAndEnvelopedData(TP7ContentInfo *self, slim_byte *in_content, slim_int in_content_len)
{
	slim_memory_free(in_content);
}

static slim_int
TP7ContentInfo_OpenDigestedData(TP7ContentInfo *self, slim_byte **out_content, slim_int *out_content_len)
{
	slim_int err;
	TP7DigestedData digested_data;

	err = TP7ContentInfo_DecodeContent(self, &digested_data);
	if (err != SLIM_E_OK)
		return err;

	/* Ugh!: nested content is not supported */
	if (!TP7ContentInfo_IsData(&digested_data.fContentInfo))
		return SLIM_E_GENERIC;

	return TP7ContentInfo_OpenData(&digested_data.fContentInfo, out_content, out_content_len);
}

static void
TP7ContentInfo_CloseDigestedData(TP7ContentInfo *self, slim_byte *in_content, slim_int in_content_len)
{
}

static slim_int
TP7ContentInfo_OpenEncryptedData(TP7ContentInfo *self, TP7KeyInfo *in_key_info, 
								 slim_byte **out_content, slim_int *out_content_len)
{
	slim_int err;
	TP7EncryptedData encrypted_data;

	err = TP7ContentInfo_DecodeContent(self, &encrypted_data);
	if (err != SLIM_E_OK)
		return err;

	return TP7EncryptedContentInfo_DecryptContent(
			&encrypted_data.fEncryptedContentInfo, in_key_info, out_content, out_content_len);
}

static void
TP7ContentInfo_CloseEncryptedData(TP7ContentInfo *self, slim_byte *in_content, slim_int in_content_len)
{
	slim_memory_free(in_content);
}

/* public */

SLIM_API void
TP7ContentInfo_Initialize(TP7ContentInfo *self)
{
	SLIM_ENTER(TP7ContentInfo_Initialize);

	slim_memset(self, 0, sizeof(*self));
}

SLIM_API void
TP7ContentInfo_Finalize(TP7ContentInfo *self)
{
	SLIM_ENTER(TP7ContentInfo_Finalize);
}

SLIM_API slim_int
TP7ContentInfo_Decode(TP7ContentInfo *self, slim_byte *in_buf, slim_int in_len)
{
	if (ASN1_DecodeObject(SLIM_PKCS7_ContentInfo, in_buf, in_len, self) != SLIM_E_OK)
		return SLIM_PX_E_DECODE;

	return SLIM_E_OK;
}

SLIM_API slim_int
TP7ContentInfo_ContentType(TP7ContentInfo *self)
{
	return TASN1Object_ToOIDInfoID(&self->fContentType);
}

SLIM_API slim_int
TP7ContentInfo_DecodeContent(TP7ContentInfo *self, void *out_object)
{
	slim_byte *buf;
	slim_int len;
	TASN1OIDInfo *info;

	info = TASN1Object_ToOIDInfo(&self->fContentType);
	if (info == slim_nil)
		return SLIM_E_GENERIC;

	buf = TASN1Object_Entity(&self->fContent);
	len = TASN1Object_EntityLen(&self->fContent);

	if (ASN1_DecodeObject(info->fSchemaID, buf, len, out_object) != SLIM_E_OK)
		return SLIM_PX_E_DECODE;

	return SLIM_E_OK;
}

slim_int
TP7ContentInfo_OpenContent(TP7ContentInfo *self, TP7KeyInfo *in_key_info, 
						   slim_byte **out_content, slim_int *out_content_len)
{
	slim_int err;

	SLIM_ASSERT(out_content != slim_nil);
	SLIM_ASSERT(out_content_len != slim_nil);

	*out_content = slim_nil;
	*out_content_len = 0;

	switch (TASN1Object_ToOIDInfoID(&self->fContentType)) {
	case SLIM_A1OID_data:
		err = TP7ContentInfo_OpenData(self, out_content, out_content_len);
		break;
	case SLIM_A1OID_signedData:
		err = TP7ContentInfo_OpenSignedData(self, out_content, out_content_len);
		break;
	case SLIM_A1OID_envelopedData:
		err = TP7ContentInfo_OpenEnvelopedData(self, in_key_info, out_content, out_content_len);
		break;
	case SLIM_A1OID_signedAndEnvelopedData:
		err = TP7ContentInfo_OpenSignedAndEnvelopedData(self, in_key_info, out_content, out_content_len);
		break;
	case SLIM_A1OID_digestedData:
		err = TP7ContentInfo_OpenDigestedData(self, out_content, out_content_len);
		break;
	case SLIM_A1OID_encryptedData:
		err = TP7ContentInfo_OpenEncryptedData(self, in_key_info, out_content, out_content_len);
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_GENERIC;
		break;
	}

	return err;
}

void
TP7ContentInfo_CloseContent(TP7ContentInfo *self, slim_byte *in_content, slim_int in_content_len)
{
	switch (TASN1Object_ToOIDInfoID(&self->fContentType)) {
	case SLIM_A1OID_data:
		TP7ContentInfo_CloseData(self, in_content, in_content_len);
		break;
	case SLIM_A1OID_signedData:
		TP7ContentInfo_CloseSignedData(self, in_content, in_content_len);
		break;
	case SLIM_A1OID_envelopedData:
		TP7ContentInfo_CloseEnvelopedData(self, in_content, in_content_len);
		break;
	case SLIM_A1OID_signedAndEnvelopedData:
		TP7ContentInfo_CloseSignedAndEnvelopedData(self, in_content, in_content_len);
		break;
	case SLIM_A1OID_digestedData:
		TP7ContentInfo_CloseDigestedData(self, in_content, in_content_len);
		break;
	case SLIM_A1OID_encryptedData:
		TP7ContentInfo_CloseEncryptedData(self, in_content, in_content_len);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

#endif /* SLIM_CONFIG_USE_PKCS7 */
