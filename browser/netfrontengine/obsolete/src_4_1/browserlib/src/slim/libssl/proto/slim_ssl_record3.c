/*
	slim_ssl_record3.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

/*====================
	Local Functions
 ====================*/
#ifdef SLIM_CONFIG_CRYPT_USE_HMAC
static void
slim_tls1_generate_mac(TSSLMAC *in_ctx, slim_byte *in_seq_num, slim_byte *in_frag, slim_int in_flag_len, 
					   slim_byte *out_mac)
{
	TCryptHMAC *ctx;

	ctx = &in_ctx->uTLSv1;
	TCryptHMAC_BeginCtx(ctx);
	TCryptHMAC_UpdateCtx(ctx, in_seq_num, 8);
	TCryptHMAC_UpdateCtx(ctx, in_frag, in_flag_len + SLIM_SSL3_REC_HEADER_SIZE);
	TCryptHMAC_EndCtx(ctx, out_mac);
}
#endif

static void
slim_ssl3_generate_mac(TSSLMAC *in_ctx, slim_byte *in_seq_num, slim_byte *in_frag, slim_int in_flag_len, 
					   slim_byte *out_mac)
{
	TMD *ctx;

	ctx = &in_ctx->uSSLv3.fCtx;	/* working area */

	*ctx = in_ctx->uSSLv3.fInnerCtx;
	TMD_UpdateCtx(ctx, in_seq_num, 8);
	TMD_UpdateCtx(ctx, in_frag, 1);	/* content type */
	TMD_UpdateCtx(ctx, in_frag + SLIM_SSL3_REC_HEAD_LEN_OFS, in_flag_len + 2);	/* length, body */
	TMD_EndCtx(ctx, out_mac);
	*ctx = in_ctx->uSSLv3.fOuterCtx;
	TMD_UpdateCtx(ctx, out_mac, TMD_Size(ctx));
	TMD_EndCtx(ctx, out_mac);
}


static void
iTSSL3_GenerateMAC(iTSSL *iself, TSSLCipherContext in_ctx, TSSLSeqNum *in_seq_num, 
				   slim_byte *in_data, slim_int in_size, slim_byte *out_mac)
{
	slim_byte seq_num[8];
	iTSSLCipherContext *ctx;

	TSSLSeqNum_ToByteArray(in_seq_num, seq_num);

	ctx = TSSLCipherContext_Lock(in_ctx);
	SLIM_ASSERT(iself->fVersion.fMinor == 0 || iself->fVersion.fMinor == 1);
	if (iself->fVersion.fMinor == 0) {
		/* SSLv3 */
		slim_ssl3_generate_mac(&ctx->fMAC, seq_num, in_data, in_size, out_mac);
	} 
#ifdef SLIM_CONFIG_CRYPT_USE_HMAC
	else {
		/* TLSv1 */
		slim_tls1_generate_mac(&ctx->fMAC, seq_num, in_data, in_size, out_mac);
	}
#endif
	TSSLCipherContext_Unlock(in_ctx);
}


/*
	A resulting cipher-text is stored in a buffer pointed by encrypted_part_start.
	That is to say, a given buffer pointed by encrypted_part_start is DESTROYED!!!
*/
static slim_int
iTSSL3_EncryptCompressed(iTSSL *iself)
{
	TSSLCipherAlgo cipher_algo;
	TSSLDigestAlgo digest_algo;

	slim_int hash_size;
	slim_int fragment_length;
	slim_int ssl_compressed_len;
	slim_int padding_length;
	slim_byte *compressed;
	slim_byte *encrypted_part_start;
	slim_byte *mac;
	slim_byte *padding_p;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	mac = slim_nil;
#endif

	SLIM_PTR_UNINITIALIZE(mac);

	SLIM_ASSERT(iself->fWriteBuf.fOfs >= 0);
	SLIM_ASSERT(iself->fWriteBuf.fLen >= 0);

	compressed = iself->fWriteBuf.fPtr + iself->fWriteBuf.fOfs;
	ssl_compressed_len = iself->fWriteBuf.fLen;

	cipher_algo = TSSLCipherSuite_CipherAlgo(iself->fCurrentCWParams.fCipherSuite);
	digest_algo = TSSLCipherSuite_DigestAlgo(iself->fCurrentCWParams.fCipherSuite);

	hash_size = TSSLDigestAlgo_DigestSize(digest_algo);

	if (TSSLCipherAlgo_IsStream(cipher_algo)) {
		padding_length = 0;
		fragment_length = ssl_compressed_len + hash_size;
	} else {
		padding_length = TSSLCipherAlgo_CalcPadLen(cipher_algo, ssl_compressed_len + hash_size + 1);
		fragment_length = ssl_compressed_len + hash_size + padding_length + 1;
	}

	encrypted_part_start = compressed + SLIM_SSL3_REC_HEADER_SIZE;

	if (hash_size > 0) {
		/* MAC */
		/* mac is stored after the content of ssl_compressed */
		mac = encrypted_part_start + ssl_compressed_len;

		/* generate MAC hash for write */
		iTSSL3_GenerateMAC(iself, iself->fCWCipherCtx, &iself->fWriteSeqNum, compressed, iself->fWriteBuf.fLen, mac);
	}

	/* write a length of cipher text, which is different from that of compressed text */
	slim_ssl_u16_to_ptr(compressed + SLIM_SSL3_REC_HEAD_LEN_OFS, fragment_length);
	if (TSSLCipherAlgo_IsStream(cipher_algo)) {
		iself->fWriteBuf.fCurLen += hash_size;
	} else {
		slim_int i;

		iself->fWriteBuf.fCurLen += (hash_size + padding_length + 1);

		/* padding */
		SLIM_ASSERT(mac != slim_nil);
		padding_p = mac + hash_size;
		for (i = 0; i < padding_length; i++) {
			*padding_p++ = (slim_byte)padding_length;
		}
		*padding_p = (slim_byte)padding_length;
	}

	iself->fWriteBuf.fLen = iself->fWriteBuf.fCurLen - iself->fWriteBuf.fOfs;

	SLIM_SSL_DEBUG_SOCK_NOTIFY_SEND_REC(iself);

	if (cipher_algo != SLIM_SSL_CIPHER_ALGO_NULL) {
		/* encrypt */
		iTSSL_EncryptBulkCipher(iself, encrypted_part_start, fragment_length);
	}

	return SLIM_E_OK;
}


/*
	A resulting compressed text is stored in a buffer pointed by cipher_part_start.
	That is to say, a given buffer pointed by cipher_part_start is DESTROYED!!!
*/
static slim_int
iTSSL3_DecryptCipherText(iTSSL *iself)
{
	TSSLCipherAlgo cipher_algo;
	TSSLDigestAlgo digest_algo;

	slim_int hash_size;
	slim_int compressed_frag_length;
	slim_int cipher_frag_length;
	slim_byte padding_length;
	slim_byte *compressed;
	slim_byte *cipher_part_start;

	SLIM_ASSERT(iself->fReadBuf.fCurLen > SLIM_SSL3_REC_HEADER_SIZE);

	compressed = iself->fReadBuf.fPtr;
	cipher_frag_length = iself->fReadBuf.fCurLen - SLIM_SSL3_REC_HEADER_SIZE;
	cipher_part_start = compressed + SLIM_SSL3_REC_HEADER_SIZE;

	cipher_algo = TSSLCipherSuite_CipherAlgo(iself->fCurrentSWParams.fCipherSuite);
	digest_algo = TSSLCipherSuite_DigestAlgo(iself->fCurrentSWParams.fCipherSuite);
	hash_size = TSSLDigestAlgo_DigestSize(digest_algo);

	if (cipher_algo != SLIM_SSL_CIPHER_ALGO_NULL) {
		if (!TSSLCipherAlgo_IsStream(cipher_algo) && (cipher_frag_length % TSSLCipherAlgo_BlkSize(cipher_algo)) != 0) {
			/*
				BulkCipher algorithm is a block cipher algorighm.
				But length is not a multiple of TSSLCipherAlgo_BlkSize().
			*/
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_DECRYPTION_FAILED, SLIM_E_GENERIC);
		}

		/* decrypt */
		iTSSL_DecryptBulkCipher(iself, cipher_part_start, cipher_frag_length);
	}

	SLIM_SSL_DEBUG_SOCK_NOTIFY_RECV_REC(iself);

	if (TSSLCipherAlgo_IsStream(cipher_algo)) {
		/* no padding */
		padding_length = 0;
		compressed_frag_length = cipher_frag_length - hash_size;
	} else {
		/* compute padding length (involving complicated pointer calculation) */
		padding_length = cipher_part_start[cipher_frag_length - 1];

		/* compute the content length of inout_compressed */
		compressed_frag_length = (slim_half)(cipher_frag_length - hash_size - padding_length - 1);
	}

	/* need to ignore the record if 0 byte application data */
	if (compressed_frag_length < 0)
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_DECRYPTION_FAILED, SLIM_E_GENERIC);

	/* If hash size is 0, that is, hash_type is Null, this code block is skipped */
	if (hash_size > 0) {
		slim_byte *mac;
		slim_byte our_mac[SLIM_SSL_MAX_HASH_LEN];

		if (TSSLCipherAlgo_IsStream(cipher_algo)) {
			iself->fReadBuf.fCurLen -= hash_size;
		} else {
			iself->fReadBuf.fCurLen -= (hash_size + padding_length + 1);
		}

		slim_ssl_u16_to_ptr(compressed + SLIM_SSL3_REC_HEAD_LEN_OFS, compressed_frag_length);

		/* MAC Verify, MAC exists compressed_frag_length behind the beginning of the decrypted block */
		mac = cipher_part_start + compressed_frag_length;

		/* generate mac for read */
		iTSSL3_GenerateMAC(iself, iself->fSWCipherCtx, &iself->fReadSeqNum, compressed, compressed_frag_length, our_mac);

		/* mac is received(decrypted) MAC, ourmac is locally-computed MAC */
		if (slim_memcmp(mac, our_mac, hash_size) != 0) {
			SLIM_SSL_DP(iself->fClass, ("iTSSL_DecryptStreamCipherText: MAC is wrong"));
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_BAD_RECORD_MAC, SLIM_SSL_E_MAC);
		}
	}

	iself->fReadBuf.fOfs = SLIM_SSL3_REC_HEADER_SIZE;
	iself->fReadBuf.fLen = iself->fReadBuf.fCurLen - SLIM_SSL3_REC_HEADER_SIZE;

	return SLIM_E_OK;
}


/*
	If in_pending was set, wait to write in_ciphertext to TCP buffuer.
*/
static slim_int
iTSSL3_SendCiphertext(iTSSL *iself, slim_bool in_pending)
{
	slim_int sent;

	if (iself->fWriteBuf.fState == SLIM_SSL_RWST_WRITE_WAIT) {
		SLIM_ASSERT(iself->fWriteBuf.fCurLen + SLIM_SSL3_REC_HEADER_SIZE <= slim_vhandle_size(iself->fWriteBuf.fHdl));
		if (in_pending) {
			/*
				iself->fWriteBuf.fCurLen : offset to next message header
				iself->fWriteBuf.fOfs    : offset to next record header
				iself->fWriteBuf.fLen    : 0
			*/
			iself->fWriteBuf.fLen = 0;
			iself->fWriteBuf.fOfs = iself->fWriteBuf.fCurLen;
			iself->fWriteBuf.fCurLen += SLIM_SSL3_REC_HEADER_SIZE;
			iself->fWriteBuf.fState = SLIM_SSL_RWST_WRITE_DONE;
			return SLIM_E_OK;
		} else {
			iself->fWriteBuf.fOfs = 0;
			iself->fWriteBuf.fLen = iself->fWriteBuf.fCurLen;
			iself->fWriteBuf.fState = SLIM_SSL_RWST_WRITE_PROGRESS;
		}
	}

	/* write content */
	sent = iTSSL_SendPacket(iself, iself->fWriteBuf.fPtr + iself->fWriteBuf.fOfs, iself->fWriteBuf.fLen);
	if (sent > 0) {
		iself->fWriteBuf.fOfs += sent;
		iself->fWriteBuf.fLen -= sent;
		if (iself->fWriteBuf.fLen > 0)
			return SLIM_E_WOULDBLOCK;
	} else {
		/* return SSL_E_SOCKET, E_WOULDBLOCK, E_IOSLEEP */
		SLIM_ASSERT(sent < 0);
		return sent;
	}

	/* finish sending */
	iself->fWriteBuf.fCurLen = iself->fWriteBuf.fOfs = iself->fWriteBuf.fLen = 0;
	iself->fWriteBuf.fState = SLIM_SSL_RWST_WRITE_DONE;
	return SLIM_E_OK;
}


static slim_int
iTSSL3_RecvCiphertext(iTSSL *iself)
{
	slim_int nread;
	slim_byte content_type, version_major, version_minor;
	slim_byte *cipher_text;

	/* What (fReadBuf.fCurLen != 0) means is that cipher-text has been received. */
	SLIM_ASSERT(iself->fReadBuf.fCurLen == 0);

	cipher_text = iself->fReadBuf.fPtr;
	if (iself->fReadBuf.fOfs < SLIM_SSL3_REC_HEADER_SIZE) {
		/* Read Header */
		if (iself->fReadBuf.fState == SLIM_SSL_RWST_READ_START)
			iself->fReadBuf.fState = SLIM_SSL_RWST_READ_HEADER;

		nread = iTSSL_RecvPacket(iself, cipher_text + iself->fReadBuf.fOfs, SLIM_SSL3_REC_HEADER_SIZE - iself->fReadBuf.fOfs);
		if (nread < 0) {
#ifdef SLIM_CONFIG_SSL_DEBUG
			if (nread == SLIM_SSL_E_EOF) {
				SLIM_SSL_DP(iself->fClass, ("iTSSL_RecvCiphertext: Fail to read header. E_EOF"));
			}
			if (nread == SLIM_SSL_E_TCP_READ) {
				SLIM_SSL_DP(iself->fClass, ("iTSSL_RecvCiphertext: Fail to read header. E_TCP_READ"));
			}
#endif /* SLIM_CONFIG_SSL_DEBUG */

			/* nread is read bytes or E_WOULDBLOCK/ISLEEP/E_EOF/E_TCP_READ */
			return nread;
		}
		iself->fReadBuf.fOfs += nread;
		if (iself->fReadBuf.fOfs < SLIM_SSL3_REC_HEADER_SIZE)
			return SLIM_E_WOULDBLOCK;

		/* Recv Header */
		SLIM_ASSERT(iself->fReadBuf.fOfs == SLIM_SSL3_REC_HEADER_SIZE);

		/* Analyze header */
		slim_ssl_ptr_to_u8(content_type, cipher_text);
		slim_ssl_ptr_to_u8(version_major, cipher_text + 1);
		slim_ssl_ptr_to_u8(version_minor, cipher_text + 2);

		/* content_type and version cheking */
		if (content_type < SLIM_SSL3_CT_CHANGE_CIPHER_SPEC || content_type > SLIM_SSL3_CT_APPLICATION_DATA || 
			version_major != 0x03 || (version_minor != 0x00 && version_minor != 0x01)) {
			if (iself->fState == SLIM_SSL3_ST_SERVER_HELLO_RECV) {
				SLIM_SSL_DP(iself->fClass, ("SSL handshake state : Maybe we get SSLv2.0 ServerHello message"));
#ifdef SLIM_CONFIG_SSL_V2_SUPPORT
				if (iTSSL_IsConnV2(iself)) {
					iself->fVersion.fMajor = 0x02;
					iself->fVersion.fMinor = 0x00;
					SLIM_SSL_SET_FLAG(iself->fFlag, SLIM_SSL_FLAG_CONN_V3TLS, slim_false);
					iself->fAlertSet = iTSSL2_Alert_Set;
					iself->fState = SLIM_SSL2_ST_SERVER_HELLO_RECV;
					/*
						iself->fReadBuf.fOfs is not cleared.
						This parameter is continuously used in SSLv2
					*/
					iself->fReadBuf.fCurLen = iself->fReadBuf.fLen = 0;
					SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_SERVER_HELLO_RECEIVE"));
					return SLIM_E_WOULDBLOCK;
				} else {
					SLIM_SSL_DP(iself->fClass, ("SSL handshake state : ... but v2.0 is not supported"));
					return (*iself->fAlertSet)(iself, SLIM_SSL_AD_HANDSHAKE_FAILURE, SLIM_E_GENERIC);
				}
#else
				SLIM_SSL_DP(iself->fClass, ("SSL handshake state : ... but v2.0 is not supported"));
				return (*iself->fAlertSet)(iself, SLIM_SSL_AD_HANDSHAKE_FAILURE, SLIM_E_GENERIC);
#endif /* SLIM_CONFIG_SSL_V2_SUPPORT */
			} else {
				SLIM_SSL_DP(iself->fClass, ("SSL handshake state : We get an unknown message"));
				return (*iself->fAlertSet)(iself, SLIM_SSL_AD_HANDSHAKE_FAILURE, SLIM_E_GENERIC);
			}
		}

		/* check length */
		slim_ssl_ptr_to_u16(iself->fReadBuf.fLen, cipher_text + SLIM_SSL3_REC_HEAD_LEN_OFS);
		if (iself->fReadBuf.fLen > SLIM_SSL3_MAX_CIPHER_TXT_LEN) {
			SLIM_SSL_DP(iself->fClass, ("iTSSL_RecvCiphertext: too long message, %d", iself->fReadBuf.fLen));
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_RECORD_OVERFLOW, SLIM_SSL_E_RECORD_LEN);
		}

		iself->fReadBuf.fLen += SLIM_SSL3_REC_HEADER_SIZE;	/* total length */
		SLIM_ASSERT(iself->fReadBuf.fLen <= slim_vhandle_size(iself->fReadBuf.fHdl));
	}

	/* Read Contents */
	nread = iTSSL_RecvPacket(iself, cipher_text + iself->fReadBuf.fOfs, iself->fReadBuf.fLen - iself->fReadBuf.fOfs);
	if (nread < 0) {
#ifdef SLIM_CONFIG_SSL_DEBUG
		if (nread == SLIM_SSL_E_EOF) {
			SLIM_SSL_DP(iself->fClass, ("iTSSL_RecvCiphertext: Fail to read contents. E_EOF"));
		}
		if (nread == SLIM_SSL_E_TCP_READ) {
			SLIM_SSL_DP(iself->fClass, ("iTSSL_RecvCiphertext: Fail to read contents. E_TCP_READ"));
		}
#endif /* SLIM_CONFIG_SSL_DEBUG */
		/* nread is read bytes or E_WOULDBLOCK/ISLEEP/E_EOF/E_TCP_READ */
		return nread;
	}
	iself->fReadBuf.fOfs += nread;

	if (iself->fReadBuf.fOfs < iself->fReadBuf.fLen)
		return SLIM_E_WOULDBLOCK;

	/* succeed in receiving SSL record */
	SLIM_ASSERT(iself->fReadBuf.fOfs == iself->fReadBuf.fLen);

	iself->fReadBuf.fCurLen = iself->fReadBuf.fLen;
	iself->fReadBuf.fOfs = 0;
	iself->fReadBuf.fState = SLIM_SSL_RWST_READ_DONE;
	return SLIM_E_OK;
}


/*========
	API
 ========*/

/*
	Send SSL reocrd

	(1) Compress plain text
	(2) Concatenate MAC
	(3) Encrypt
	(4) send
*/
slim_int
iTSSL3_Send(iTSSL *iself, slim_bool in_pending)
{
	slim_int status;

	if (iself->fWriteBuf.fState == SLIM_SSL_RWST_WRITE_START) {
		if (iself->fWriteBuf.fCurLen > slim_vhandle_size(iself->fWriteBuf.fHdl)) {
			SLIM_SSL_DP(iself->fClass, ("iTSSL3_Send: buffer overflow!!!"));
			return SLIM_E_GENERIC;
		}

		/*
			iself->fWriteBuf.fCurLen : current buffer length
			iself->fWriteBuf.fOfs    : offset to SSL record header
			iself->fWriteBuf.fLen    : content length
		*/
		SLIM_ASSERT(iself->fWriteBuf.fCurLen == iself->fWriteBuf.fOfs + iself->fWriteBuf.fLen + SLIM_SSL3_REC_HEADER_SIZE);

		if ((status = iTSSL3_EncryptCompressed(iself)) != SLIM_E_OK)
			return status;

		iself->fWriteBuf.fState = SLIM_SSL_RWST_WRITE_WAIT;
	}

	if ((status = iTSSL3_SendCiphertext(iself, in_pending)) != SLIM_E_OK)
		return status;

	/* increment sequence number */
	TSSLSeqNum_Inc(&iself->fWriteSeqNum);
	SLIM_SSL_DEBUG_SOCK_NOTIFY_WRITE_SEQNUM(iself);

	if (!in_pending) {
		iself->fPendingWriteSeqNum = iself->fWriteSeqNum;
	}

	iself->fWriteBuf.fState = SLIM_SSL_RWST_NOTHING;
	return SLIM_E_OK;
}


/*
	Receive SSL record

	(1) recv
	(2) Decrypt
	(3) Detach and Verify MAC
	(4) Uncompress
*/
slim_int
iTSSL3_Recv(iTSSL *iself)
{
    slim_int status;
	
	/* decompression is not implemented */
	
	if ((status = iTSSL3_RecvCiphertext(iself)) != SLIM_E_OK)
		return status;

	/* cipher text is stored at iself->fBuf */
	if ((status = iTSSL3_DecryptCipherText(iself)) != SLIM_E_OK)
		return status;

    /* increment sequence number */
    TSSLSeqNum_Inc(&iself->fReadSeqNum);
	SLIM_SSL_DEBUG_SOCK_NOTIFY_READ_SEQNUM(iself);

	iself->fReadBuf.fState = SLIM_SSL_RWST_NOTHING;
    return SLIM_E_OK;
}


/*
	MAC
*/
void
TSSLv3MAC_Initialize(TSSLv3MAC *self, slim_int in_algo, slim_byte *in_key, slim_word in_len)
{
	slim_int pad_len;
	TMD *inner, *outer;

	pad_len = (in_algo == SLIM_CRYPT_MD_ALGO_MD5 ? 48 : 40 /* SHA-1 */);

	inner = &self->fInnerCtx;
	outer = &self->fOuterCtx;

	TMD_Initialize(inner, in_algo);
	TMD_Initialize(outer, in_algo);

	/* inner digest */
	TMD_BeginCtx(inner);
	TMD_UpdateCtx(inner, in_key, in_len);
	TMD_UpdateCtx(inner, (slim_byte *)cSlim_SSL3Padding0x36, pad_len);

	/* outer digest */
	TMD_BeginCtx(outer);
	TMD_UpdateCtx(outer, in_key, in_len);
	TMD_UpdateCtx(outer, (slim_byte *)cSlim_SSL3Padding0x5c, pad_len);
}


void
TSSLv3MAC_Finalize(TSSLv3MAC *self)
{
	TMD_Finalize(&self->fOuterCtx);
	TMD_Finalize(&self->fInnerCtx);
}


/*
	Balk Cipher
*/
void
TSSLCipherContext_EncryptDecrypt(TSSLCipherContext self, slim_byte *inout_buf, slim_int in_len)
{
    iTSSLCipherContext *ctx;

	ctx = TSSLCipherContext_Lock(self);
	TSymCipher_Update(&ctx->fBulkCipher, inout_buf, in_len, inout_buf);
	TSSLCipherContext_Unlock(self);
}

#endif /* SLIM_CONFIG_USE_SSL */
