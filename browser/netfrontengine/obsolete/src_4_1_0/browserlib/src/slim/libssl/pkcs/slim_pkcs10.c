/*
	slim_pkcs10.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_PKCS10_H_PRIVATE

/*=============
	PKCS #10
 =============*/

/*--------
	API
 --------*/

/*
	CertificationRequestInfo ::= SEQUENCE {
		version INTEGER { v1(0) } (v1,...),
		subject Name,
		subjectPKInfo SubjectPublicKeyInfo{{ PKInfoAlgorithms }},
		attributes [0] Attributes{{ CRIAttributes }}
	}

	encode CertificationRequestInfo without attributes if in_proc == slim_nil
*/
slim_int
slim_p10_encode_cert_req_info(TCertName *in_names, slim_int in_num, 
							  slim_int in_algo, TRSAPublicKey *in_public, 
							  TP10EncodeAttributesProc in_proc, void *in_arg, slim_byte *out_der)
{
	slim_int content_len, len, len_octs;
	slim_byte version = 0;	/* default */

	/* 1. measure content length */

	/* version */
#ifdef SLIM_CONFIG_USE_SSL
	content_len = TDER_EncodeInt(slim_true, &version, 1, slim_nil);
#else
	content_len = 0;
#endif

	if (content_len < 0)
		return -1;

	/* subject */
#ifdef SLIM_CONFIG_USE_SSL
	len = TDER_EncodeName(in_names, in_num, slim_nil);
#else
	len = 0;
#endif

	if (len < 0)
		return -1;
	content_len += len;

	/* subjectPKInfo */
#ifdef SLIM_CONFIG_USE_SSL
	len = TDER_EncodeRSAPublicKeyInfo(in_algo, in_public, slim_nil);
#else
	len = 0;
#endif

	if (len < 0)
		return -1;
	content_len += len;

	/* attributes */
	if (in_proc) {
		len = (*in_proc)(in_arg, slim_nil);
		if (len < 0)
			return -1;
	} else {
		/* no attributes */
		len = 2;
	}
	content_len += len;


	/* 2. write if out_buf != slim_nil */

	/* tag */
	if (out_der)
		*out_der++ = SLIM_BER_TAG_CLASS_UNIV | SLIM_BER_TAG_CONSTRUCTED | SLIM_BER_TAG_TYPE_SEQUENCE;

	/* length */
#ifdef SLIM_CONFIG_USE_SSL
	len_octs = TDER_EncodeLenOcts(content_len, out_der);
#else
	len_octs = 0;
#endif

	if (len_octs < 0)
		return -1;

	/* content */
	if (out_der) {
		out_der += len_octs;
#ifdef SLIM_CONFIG_USE_SSL
		out_der += TDER_EncodeInt(slim_true, &version, 1, out_der);
		out_der += TDER_EncodeName(in_names, in_num, out_der);
		out_der += TDER_EncodeRSAPublicKeyInfo(in_algo, in_public, out_der);
#endif
		if (in_proc) {
			out_der += (*in_proc)(in_arg, out_der);
		} else {
			/* no attributes */
			*out_der = SLIM_BER_TAG_CLASS_CTXSP | SLIM_BER_TAG_CONSTRUCTED | 0x00;
			out_der++;
			*out_der = 0x00;
		}
	}

	return 1 + len_octs + content_len;
}


/*
	CertificationRequest ::= SEQUENCE {
		certificationRequestInfo CertificationRequestInfo,
		signatureAlgorithm AlgorithmIdentifier{{ SignatureAlgorithms }},
		signature BIT STRING
	}
*/
slim_int
slim_p10_encode_cert_req(slim_byte *in_info, slim_int in_info_len, slim_int in_algo, 
						 slim_byte *in_sign, slim_int in_sign_len, slim_byte *out_der)
{
	slim_int content_len, len, len_octs;

	/* 1. measure content length */

	/* certificateRequestInfo is already encoded */
	content_len = in_info_len;

	/* signatureAlgorithm */
#ifdef SLIM_CONFIG_USE_SSL
	len = TDER_EncodeSignAlgo(in_algo, slim_nil);
#else
	len = 0;
#endif

	if (len < 0)
		return -1;
	content_len += len;

	/* signature */
#ifdef SLIM_CONFIG_USE_SSL
	len = TDER_EncodeBitStr(in_sign, in_sign_len*8, slim_nil);
#else
	len = 0;
#endif

	if (len < 0)
		return -1;
	content_len += len;


	/* 2. write if out_buf != slim_nil */

	/* tag */
	if (out_der)
		*out_der++ = SLIM_BER_TAG_CLASS_UNIV | SLIM_BER_TAG_CONSTRUCTED | SLIM_BER_TAG_TYPE_SEQUENCE;

	/* length */
#ifdef SLIM_CONFIG_USE_SSL
	len_octs = TDER_EncodeLenOcts(content_len, out_der);
#else
	len_octs = 0;
#endif

	if (len_octs < 0)
		return -1;

	/* content */
	if (out_der) {
		out_der += len_octs;
		out_der = (slim_byte *)slim_memcpy(out_der, in_info, in_info_len) + in_info_len;
#ifdef SLIM_CONFIG_USE_SSL
		out_der += TDER_EncodeSignAlgo(in_algo, out_der);
		TDER_EncodeBitStr(in_sign, in_sign_len*8, out_der);
#endif
	}

	return 1 + len_octs + content_len;
}


/*
	make CertificationRequest without attributes if in_proc == slim_nil
*/
slim_int
slim_p10_make_cert_req(TCertName *in_names, slim_int in_num, 
					   slim_int in_algo, TRSAPrivateKey *in_private, 
					   TP10EncodeAttributesProc in_proc, void *in_arg, slim_byte **out_cert_req)
{
	TRSAPublicKey pub_key;

	slim_byte *info = slim_nil;
	slim_int info_len;
	slim_byte *sign = slim_nil;
	slim_int sign_len = 0;
	slim_byte *cert_req = slim_nil;
	slim_int cert_req_len;

	if (out_cert_req == slim_nil)
		return -1;

	*out_cert_req = slim_nil;

#ifdef SLIM_CONFIG_CRYPT_USE_RSA
	TRSAPublicKey_Initialize(&pub_key);

	/* extract public key from private key */
	(void)TRSAPrivateKey_ExtractPublicKey(in_private, slim_true /* ref */, &pub_key);
#endif

	/* certification request infomation */
	info_len = slim_p10_encode_cert_req_info(
				in_names, in_num, SLIM_BER_OID_ALGO_RSA, &pub_key, in_proc, in_arg, slim_nil);
	if (info_len < 0)
		goto err;
	SLIM_FROM_PUSH(SLIM_SSL_FROM_PKCS);
	info = slim_memory_alloc(info_len);
	SLIM_FROM_POP();
	if (info == slim_nil)
		goto err;
	slim_p10_encode_cert_req_info(in_names, in_num, SLIM_BER_OID_ALGO_RSA, &pub_key, in_proc, in_arg, info);

	/* signature */
	SLIM_FROM_PUSH(SLIM_SSL_FROM_PKCS);
	sign = slim_memory_alloc(in_private->fModulus.fLen);
	SLIM_FROM_POP();
	if (sign == slim_nil)
		goto err;
#ifdef SLIM_CONFIG_CRYPT_USE_RSA
	sign_len = TRSAPrivateKey_Sign(in_private, in_algo, info, info_len, sign);
	if (sign_len < 0)
		goto err;
	SLIM_ASSERT(sign_len <= in_private->fModulus.fLen);
	SLIM_ASSERT(TRSAPublicKey_Verify(&pub_key, in_algo, info, info_len, sign, sign_len));
#endif

	/* certification request */
	cert_req_len = slim_p10_encode_cert_req(info, info_len, in_algo, sign, (slim_int)sign_len, slim_nil);
	if (cert_req_len < 0)
		goto err;
	SLIM_FROM_PUSH(SLIM_SSL_FROM_PKCS);
	cert_req = slim_memory_alloc(cert_req_len);
	SLIM_FROM_POP();
	if (cert_req == slim_nil)
		goto err;
	slim_p10_encode_cert_req(info, info_len, in_algo, sign, (slim_int)sign_len, cert_req);
	slim_memory_free(info);
	slim_memory_free(sign);

#ifdef SLIM_CONFIG_CRYPT_USE_RSA
	TRSAPublicKey_Initialize(&pub_key);
#endif

	*out_cert_req = cert_req;
	return cert_req_len;

err:
	if (info)
		slim_memory_free(info);
	if (sign)
		slim_memory_free(sign);

#ifdef SLIM_CONFIG_CRYPT_USE_RSA
	TRSAPublicKey_Finalize(&pub_key);
#endif

	return -1;
}

#endif /* SLIM_PKCS10_H */
