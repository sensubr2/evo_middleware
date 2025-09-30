/*
	slim_ssl_tls_extension.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

/*-------------------------------------------------
  RFC5746 TLS Renegotiation Indication Extension
 --------------------------------------------------*/

#define SLIM_TLS_EXTENSION_TYPE_RENEGOTIATION_INDICATION 0xFF01

static slim_int
iTSSL_PackTLSRenegotiationIndication(iTSSL *iself, slim_byte *out_buf)
{
	slim_byte *packer;
	slim_int type;

	packer = out_buf;

	if (SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_RECV_HELLO_REQUEST)) {
		SLIM_ASSERT(iself->fClientVerifyDataLen > 0);

		type = SLIM_TLS_EXTENSION_TYPE_RENEGOTIATION_INDICATION;
		slim_ssl_u16_to_ptr(packer, type);
		packer += 2;

		slim_ssl_u16_to_ptr(packer, iself->fClientVerifyDataLen + 1);
		packer += 2;

		slim_ssl_u8_to_ptr(packer++, iself->fClientVerifyDataLen);

		slim_memcpy(packer, iself->fClientVerifyData, iself->fClientVerifyDataLen);
		packer += iself->fClientVerifyDataLen;
	}

	return packer - out_buf;
}

static slim_int
iTSSL_OnPresentTLSRenegotiationIndication(iTSSL *iself, slim_byte *in_buf, slim_int in_len)
{
	slim_int len;
	slim_byte *p;

	p = in_buf;
	slim_ssl_ptr_to_u8(len, p++);

	if (in_len != len + 1) {
		/* Wrong length. */
		SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_SECURE_RENEGOTIATION, slim_false);
		SLIM_SSL_DP(iself->fClass, ("iTSSL3_ServerHello_Unpack : Mismatched length of RFC5746 RI"));
		return SLIM_E_GENERIC;
	}

	if (!SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_RECV_HELLO_REQUEST)) {
		/* Initial handshake */
		SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_SECURE_RENEGOTIATION, slim_true);
		if (len == 0) {
			return SLIM_E_OK;
		} else {
			SLIM_SSL_DP(iself->fClass, ("iTSSL3_ServerHello_Unpack : Wrong RFC5746 RI for initial handshake"));
			return SLIM_E_GENERIC;
		}
	} else {
		/* Renegotiation handshake */
		if (!SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_SECURE_RENEGOTIATION)) {
			SLIM_SSL_DP(iself->fClass, ("iTSSL3_ServerHello_Unpack : RFC5746 RI from non-RFC5746 server in renegotiation handshake"));
			return SLIM_E_GENERIC;
		} else {
			if (len == iself->fClientVerifyDataLen + iself->fServerVerifyDataLen
				&& slim_memcmp(p, iself->fClientVerifyData, iself->fClientVerifyDataLen) == 0
				&& slim_memcmp(p + iself->fClientVerifyDataLen, iself->fServerVerifyData, iself->fServerVerifyDataLen) == 0) {
				return SLIM_E_OK;
			} else {
				SLIM_SSL_DP(iself->fClass, ("iTSSL3_ServerHello_Unpack : Mismatched RFC5746 RI for renegotiation handshake"));
				return SLIM_E_GENERIC;
			}
		}
	}
}

static slim_int
iTSSL_OnAbsentTLSRenegotiationIndication(iTSSL *iself)
{
	if (!SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_RECV_HELLO_REQUEST)) {
		/* Initial handshake */
		SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_SECURE_RENEGOTIATION, slim_false);
		if (!SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_OPT_ALLOW_NON_RFC5746_HANDSHAKE)) {
			return SLIM_E_GENERIC;
		} else {
			return SLIM_E_OK;
		}
	} else {
		/* Renegotiation handshake */
		if (SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_SECURE_RENEGOTIATION)) {
			SLIM_SSL_DP(iself->fClass, ("iTSSL3_ServerHello_Unpack : No RFC5746 RI from RFC5746 server in renegotiation handshake"));
			return SLIM_E_GENERIC;
		} else {
			return SLIM_E_OK;
		}
	}
}

static void
TTLSExtension_RenegotiationIndication_Initialize(TTLSExtension *IF)
{
	IF->fType = SLIM_TLS_EXTENSION_TYPE_RENEGOTIATION_INDICATION;
	IF->fPack = iTSSL_PackTLSRenegotiationIndication;
	IF->fOnPresent = iTSSL_OnPresentTLSRenegotiationIndication;
	IF->fOnAbsent = iTSSL_OnAbsentTLSRenegotiationIndication;
}


/*---------------------------------------------------
  RFC4366 Transport Layer Security (TLS) Extensions
 ----------------------------------------------------*/

void
iTSSL_InitializeTLSExtensions(iTSSL *iself)
{
	SLIM_ASSERT(iself->fTLSExtensionsNum == 0);

	TTLSExtension_RenegotiationIndication_Initialize(&iself->fTLSExtensions[iself->fTLSExtensionsNum++]);

	SLIM_ASSERT(iself->fTLSExtensionsNum <= SLIM_SSL_MAX_EXTENSION_NUM);
}

void
iTSSL_FinalizeTLSExtensions(iTSSL *iself)
{
	/* Do nothing. */
}

#endif /* SLIM_CONFIG_USE_SSL */
