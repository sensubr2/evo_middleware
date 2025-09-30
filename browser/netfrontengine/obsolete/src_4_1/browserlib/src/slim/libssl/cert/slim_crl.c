/*
	slim_crl.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

TCRL *
CRL_New(void)
{
	TCRL *crl;

	SLIM_FROM_PUSH(SLIM_SSL_FROM_SSL);
	crl = slim_memory_zeroalloc(sizeof(TCRL));
	SLIM_FROM_POP();

	return crl;
}


void
TCRL_Delete(TCRL *self)
{
	slim_memory_free(self);
}


slim_int
TCRL_PeekIssuerRDN(TCRL *self, slim_int in_attr, slim_int *inout_offset, slim_byte **out_str)
{
	slim_int len;

	if (*inout_offset == 0) {
		if (!TCertDN_BeginPeekRDN(&self->fIssuer, in_attr))
			return -1;
	}

	len = TCertDN_PeekRDN(&self->fIssuer, (slim_char **)out_str);
	if (len < 0)
		TCertDN_EndPeekRDN(&self->fIssuer);

	return len;
}


/*=================
	CRL Verifier
 =================*/
slim_int
TCRL_Verify(TCRL *self, TCert *in_cert, slim_time *in_time)
{
	if (self->fSignAlgo == SLIM_CRL_SIGN_ALGO_UNKNOWN)
		return SLIM_CRL_E_VERIFY;

#ifdef SLIM_CONFIG_CRYPT_USE_RSA
	if (TRSAPublicKey_Verify(&in_cert->fPublicKey, self->fSignAlgo, 
			self->fTBSCertList, self->fRevokedListLen, self->fSign, self->fSignLen))
		return SLIM_CRL_E_OK;
	else
		return SLIM_CRL_E_VERIFY;
#else
	return SLIM_CRL_E_VERIFY;
#endif
}


/*================
	CRL Decoder
 ================*/
slim_int
TCRL_Decode(TCRL *self, slim_byte *in_der, slim_int in_len)
{
	if (TBER_DecodeCRL(in_der, in_len, self) != SLIM_BER_E_OK)
		return SLIM_CRL_E_DECODE;

	return SLIM_CRL_E_OK;
}


/*=======================
	Revocation Checker
 =======================*/
slim_bool
TCRL_IsCertRevoked(TCRL *self, TCertSerNo *in_ser_no, slim_time *out_time)
{
	slim_int len;
	slim_int list_len;
	slim_byte *list;
	TCertSerNo ser_no;
	slim_time  time;

	list_len = self->fRevokedListLen;
	list = self->fRevokedList;

	if (list == slim_nil || list_len <= 0)
		return slim_false;

	while (list_len > 0) {
		/* It is not necessary to check result of TCRL_DecodeRevokedCert(), because already cheched. */
		len = TBER_DecodeRevokedCert(list, list_len, self, &ser_no, &time);

		if (ser_no.fLen == in_ser_no->fLen && !slim_memcmp(ser_no.fData, in_ser_no->fData, ser_no.fLen)) {
			if (out_time != slim_nil)
				*out_time = time;
			break;
		}

		list += len;
		list_len -= len;
	}

	return (list_len > 0 ? slim_true : slim_false);
}

#endif /* SLIM_CONFIG_USE_SSL */
