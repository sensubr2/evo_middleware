/*
	slim_ssl_record2.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

#ifndef SLIM_CONFIG_SSL_V2_SUPPORT
SLIM_ROM slim_byte cSlim_SSLRECORD2 = 1;	/* to avoid empty .c file */

#else /* SLIM_CONFIG_SSL_V2_SUPPORT */


/*====================
	Local Functions
 ====================*/

static slim_int
iTSSL2_RecvRecord(iTSSL *iself, slim_int *out_header_len, slim_int *out_record_len, slim_int *out_padding_len)
{
	slim_byte *unpacker;
	slim_int nread;
	slim_half tmp;

	unpacker = iself->fReadBuf.fPtr;

	/* recv header
		record length > 3-bytes
	*/
	if (iself->fReadBuf.fOfs < 3) {

		if (iself->fReadBuf.fState == SLIM_SSL_RWST_READ_START)
			iself->fReadBuf.fState = SLIM_SSL_RWST_READ_HEADER;

		nread = iTSSL_RecvPacket(iself, unpacker + iself->fReadBuf.fOfs, 3 - iself->fReadBuf.fOfs);
		if (nread < 0) {
#ifdef SLIM_CONFIG_SSL_DEBUG
			if (nread == SLIM_SSL_E_EOF) {
				SLIM_SSL_DP(iself->fClass, ("iTSSL2_RecvRecord: Fail to read header. E_EOF"));
			}
			if (nread == SLIM_SSL_E_TCP_READ) {
				SLIM_SSL_DP(iself->fClass, ("iTSSL2_RecvRecord: Fail to read header. E_TCP_READ"));
			}
#endif /* SLIM_CONFIG_SSL_DEBUG */
			/* nread is read bytes or E_WOULDBLOCK/ISLEEP/E_EOF/E_TCP_READ */
			return nread;
		}
		iself->fReadBuf.fOfs += nread;
		if (iself->fReadBuf.fOfs < 3)
			return SLIM_E_WOULDBLOCK;

		iself->fReadBuf.fState = SLIM_SSL_RWST_READ_CONTENT;
	}

	if (*unpacker & 0x80) {
		/* two bytes header - no padding */
		*out_header_len = 2;
		slim_ssl_ptr_to_u16(tmp, unpacker);
		unpacker += 2;
		*out_record_len = tmp & 0x7fff;
		*out_padding_len = 0;
	} else {
		/* three bytes header */
		*out_header_len = 3;
		slim_ssl_ptr_to_u16(tmp, unpacker);
		unpacker += 2;
		*out_record_len = tmp & 0x3fff;
		*out_padding_len = *unpacker++;
	}

	iself->fReadBuf.fLen = *out_header_len + *out_record_len;	/* total length */

	if (iself->fReadBuf.fLen > slim_vhandle_size(iself->fReadBuf.fHdl)) {
		slim_bool ok;

		SLIM_SSL_DP(iself->fClass, ("iTSSL2_RecvRecord: try to reallocate buffer"));

		slim_vhandle_unlock(iself->fReadBuf.fHdl);
		if (!SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_FULL_DUPLEX))
			slim_vhandle_unlock(iself->fWriteBuf.fHdl);
		SLIM_FROM_PUSH(SLIM_SSL_FROM_SSL);
		ok = slim_vhandle_realloc(iself->fReadBuf.fHdl, iself->fReadBuf.fLen);
		SLIM_FROM_POP();
		iself->fReadBuf.fPtr = slim_vhandle_lock(iself->fReadBuf.fHdl);
		if (!SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_FULL_DUPLEX))
			iself->fWriteBuf.fPtr = slim_vhandle_lock(iself->fWriteBuf.fHdl);

		if (!ok) {
			SLIM_SSL_DP(iself->fClass, ("iTSSL2_RecvRecord: fail to reallocate buffer"));
			return SLIM_E_NOMEM;
		}
	}

	/* recv record */
	if (iself->fReadBuf.fOfs < iself->fReadBuf.fLen) {
		nread = iTSSL_RecvPacket(iself, iself->fReadBuf.fPtr + iself->fReadBuf.fOfs, iself->fReadBuf.fLen - iself->fReadBuf.fOfs);
		if (nread < 0) {
#ifdef SLIM_CONFIG_SSL_DEBUG
			if (nread == SLIM_SSL_E_EOF) {
				SLIM_SSL_DP(iself->fClass, ("iTSSL2_RecvRecord: Fail to read contents. E_EOF"));
			}
			if (nread == SLIM_SSL_E_TCP_READ) {
				SLIM_SSL_DP(iself->fClass, ("iTSSL2_RecvRecord: Fail to read contents. E_TCP_READ"));
			}
#endif /* SLIM_CONFIG_SSL_DEBUG */

			/* nread is read bytes or E_WOULDBLOCK/ISLEEP/E_EOF/E_TCP_READ */
			return nread;
		}
		iself->fReadBuf.fOfs += nread;
		if (iself->fReadBuf.fOfs < iself->fReadBuf.fLen)
			return SLIM_E_WOULDBLOCK;
	}

	iself->fReadBuf.fOfs = 0;
	iself->fReadBuf.fState = SLIM_SSL_RWST_READ_DONE;

	return SLIM_E_OK;
}


static slim_int
iTSSL2_SendRecord(iTSSL *iself)
{
	slim_int sent;

	if (iself->fWriteBuf.fState == SLIM_SSL_RWST_WRITE_WAIT) {
		iself->fWriteBuf.fState = SLIM_SSL_RWST_WRITE_PROGRESS;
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
iTSSL2_PrependHeader(iTSSL *iself, slim_byte *out_header, slim_int in_header_len,
					 slim_int in_record_len, slim_int in_padding_len)
{
	slim_half tmp;
	slim_byte *packer;
	
	packer = out_header;
	if (in_header_len == 2) {
		SLIM_ASSERT(in_record_len <= SLIM_SSL2_2BH_MAX_CIPHER_TXT_LEN);
		tmp = (slim_half)in_record_len;
		tmp = (slim_half)(tmp | 0x8000);	/* set the most significant bit */
		slim_ssl_u16_to_ptr(packer, tmp);
	} else {
		SLIM_ASSERT(in_record_len <= SLIM_SSL2_2BH_MAX_CIPHER_TXT_LEN);
		tmp = (slim_half)in_record_len;
		tmp = (slim_half)(tmp & 0x7fff);	/* unset the most significant bit */
		slim_ssl_u16_to_ptr(packer, tmp);
		packer += 2;
		slim_ssl_u8_to_ptr(packer, in_padding_len);
	}
	return SLIM_E_OK;
}


void
TSSLv2MAC_Initialize(TSSLv2MAC *self, slim_int in_algo, slim_byte *in_key, slim_word in_len)
{
	SLIM_ASSERT(in_algo == SLIM_CRYPT_MD_ALGO_MD5);

	self->fKeySize = in_len;
	slim_memcpy(self->fKey, in_key, in_len);
	TMD_Initialize(&self->fCtx, in_algo);
}


void
TSSLv2MAC_Finalize(TSSLv2MAC *self)
{
	TMD_Finalize(&self->fCtx);
	slim_memset(self->fKey, 0, self->fKeySize);
	self->fKeySize = 0;
}


static void
iTSSL2_PrependMAC(iTSSL *iself, slim_byte *in_data, slim_int in_size, slim_byte *out_mac)
{
	iTSSLCipherContext *cipher;
	TMD *ctx;
	slim_byte seq_num[4];

	cipher = TSSLCipherContext_Lock(iself->fCWCipherCtx);
	ctx = &cipher->fMAC.uSSLv2.fCtx;

	TMD_BeginCtx(ctx);

	/* key */
	TMD_UpdateCtx(ctx, cipher->fMAC.uSSLv2.fKey, cipher->fMAC.uSSLv2.fKeySize);

	/* actual data + padding */
	TMD_UpdateCtx(ctx, in_data, in_size);
	
	/* sequence number */
	slim_ssl_u32_to_ptr(seq_num, iself->fWriteSeqNum.fLo);
	TMD_UpdateCtx(ctx, seq_num, 4);

	/* prepend */
	TMD_EndCtx(ctx, out_mac);

	TSSLCipherContext_Unlock(iself->fCWCipherCtx);
}


static slim_int
iTSSL2_VerifyMAC(iTSSL *iself, slim_byte *in_record, slim_int in_record_len)
{
	iTSSLCipherContext *cipher;
	TMD *ctx;
	slim_byte digest[SLIM_CRYPT_MD5_DIGESTSIZE];
	slim_byte seq_num[4];

	if (in_record_len <= SLIM_SSL2_MAC_SIZE)
		return SLIM_E_GENERIC;

	cipher = TSSLCipherContext_Lock(iself->fSWCipherCtx);
	ctx = &cipher->fMAC.uSSLv2.fCtx;

	TMD_BeginCtx(ctx);

	/* key */
	TMD_UpdateCtx(ctx, cipher->fMAC.uSSLv2.fKey, cipher->fMAC.uSSLv2.fKeySize);

	/* actual data */
	TMD_UpdateCtx(ctx, in_record + SLIM_SSL2_MAC_SIZE, in_record_len - SLIM_SSL2_MAC_SIZE);

	/* sequence number */
	slim_ssl_u32_to_ptr(seq_num, iself->fReadSeqNum.fLo);
	TMD_UpdateCtx(ctx, seq_num, 4);

	TMD_EndCtx(ctx, digest);

	TSSLCipherContext_Unlock(iself->fSWCipherCtx);

	/* check mac */
	if (slim_memcmp(digest, in_record, SLIM_SSL2_MAC_SIZE) != 0) {
		SLIM_SSL_DP(iself->fClass, ("iTSSL2_VerifyMAC: MAC is wrong"));
		return SLIM_SSL_E_MAC;
	}
	
	return SLIM_E_OK;
}



/*========
	API 
 ========*/

/*
	Send SSL record

	(1) Prepend two or three bytes header & MAC
	(2) Encrypt
	(3) send
*/
slim_int
iTSSL2_Send(iTSSL *iself)
{
	slim_int status;

	if (iself->fWriteBuf.fState == SLIM_SSL_RWST_WRITE_START) {
		TSSLCipherAlgo cipher_algo;
		TSSLDigestAlgo digest_algo;
		slim_int header_len, mac_len, msg_len, padding_len, content_len;
		slim_byte *data, *mac, *header;

		msg_len = iself->fWriteBuf.fLen;

		cipher_algo = TSSLCipherSuite_CipherAlgo(iself->fCurrentCWParams.fCipherSuite);
		digest_algo = TSSLCipherSuite_DigestAlgo(iself->fCurrentCWParams.fCipherSuite);

		mac_len = TSSLDigestAlgo_DigestSize(digest_algo);
		padding_len = TSSLCipherAlgo_CalcPadLen(cipher_algo, mac_len + msg_len);
		header_len = (padding_len ? 3 : 2);

		content_len = mac_len + msg_len + padding_len;

		SLIM_ASSERT(header_len + mac_len <= SLIM_SSL2_MSG_OFS);
		data = iself->fWriteBuf.fPtr + iself->fWriteBuf.fOfs;
		mac = data - mac_len;
		header = mac - header_len;

		/* check size */
		if ((header_len + content_len > slim_vhandle_size(iself->fWriteBuf.fHdl)) ||
			(header_len == 2 && content_len > SLIM_SSL2_2BH_MAX_CIPHER_TXT_LEN)   || 
			(header_len == 3 && content_len > SLIM_SSL2_3BH_MAX_CIPHER_TXT_LEN)      ) {
			/* buffer overflow or too long message */
			SLIM_SSL_DP(iself->fClass, ("iTSSL2_Send: %d-byte header, too long message, %d", header_len, content_len));
			return SLIM_SSL_E_RECORD_LEN;
		}
	
		/* prepend the header */
		status = iTSSL2_PrependHeader(iself, header, header_len, content_len, padding_len);
		if (status != SLIM_E_OK)
			return status;

		/*
			iself->fWriteBuf.fOfs : offset to record header
			iself->fWriteBuf.fLen : record length
		*/
		iself->fWriteBuf.fOfs = header - iself->fWriteBuf.fPtr;
		iself->fWriteBuf.fLen = header_len + content_len;

		if (mac_len > 0) {
			/* prepend the MAC */
			iTSSL2_PrependMAC(iself, data, msg_len + padding_len, mac);
		}

		SLIM_SSL_DEBUG_SOCK_NOTIFY_SEND_REC(iself);

		if (cipher_algo != SLIM_SSL_CIPHER_ALGO_NULL) {
			/* encrypt [mac, message, padding] */
			iTSSL_EncryptBulkCipher(iself, mac, content_len);
		}

		/* increment sequence number */
		TSSLSeqNum_Inc(&iself->fWriteSeqNum);
		SLIM_SSL_DEBUG_SOCK_NOTIFY_WRITE_SEQNUM(iself);

		iself->fWriteBuf.fState = SLIM_SSL_RWST_WRITE_WAIT;
	}
	
	/* send them */
	if ((status = iTSSL2_SendRecord(iself)) < 0)
		return status;

	iself->fWriteBuf.fState = SLIM_SSL_RWST_NOTHING;
	
	return SLIM_E_OK;
}


/*
	Receive SSL record

	(1) recv
	(2) Decrypt
	(3) Detach and Verify MAC
*/
slim_int
iTSSL2_Recv(iTSSL *iself)
{
	TSSLCipherAlgo cipher_algo;
	TSSLDigestAlgo digest_algo;
	slim_int status;
	slim_int len;
	slim_int mac_len;
	slim_int record_len, header_len, padding_len;
	slim_byte *record;

	cipher_algo = TSSLCipherSuite_CipherAlgo(iself->fCurrentSWParams.fCipherSuite);
	digest_algo = TSSLCipherSuite_DigestAlgo(iself->fCurrentSWParams.fCipherSuite);

	mac_len = TSSLDigestAlgo_DigestSize(digest_algo);

	/* recv a record */
	if ((status = iTSSL2_RecvRecord(iself, &header_len, &record_len, &padding_len)) != SLIM_E_OK)
		return status;

	record = iself->fReadBuf.fPtr + header_len;
	len = record_len - mac_len - padding_len;

	if (len <= 0)
		return SLIM_E_GENERIC;

	if (cipher_algo != SLIM_SSL_CIPHER_ALGO_NULL) {
		if (!TSSLCipherAlgo_IsStream(cipher_algo) && (record_len % TSSLCipherAlgo_BlkSize(cipher_algo)) != 0) {
			/*
				BulkCipher algorithm is a block cipher algorighm.
				But length is not a multiple of TSSLCipherAlgo_BlkSize().
			*/
			return SLIM_E_GENERIC;
		}

		/* decrypt the record */
		iTSSL_DecryptBulkCipher(iself, record, record_len);
	}

	SLIM_SSL_DEBUG_SOCK_NOTIFY_RECV_REC(iself);

	if (mac_len > 0) {
		/* check the MAC */
		if ((status = iTSSL2_VerifyMAC(iself, record, record_len)) != SLIM_E_OK)
			return status;
	}

	/*
		iself->fReadBuf.fCurLen : current buffer length
		iself->fReadBuf.fOfs    : offset to handshake message
		iself->fReadBuf.fLen    : handshake message length
	*/
	iself->fReadBuf.fCurLen = header_len + record_len - padding_len;
	iself->fReadBuf.fOfs = header_len + mac_len;
	iself->fReadBuf.fLen = len;

	/* increment sequence number */
	TSSLSeqNum_Inc(&iself->fReadSeqNum);
	SLIM_SSL_DEBUG_SOCK_NOTIFY_READ_SEQNUM(iself);

	iself->fReadBuf.fState = SLIM_SSL_RWST_NOTHING;

	if (iself->fReadBuf.fPtr[iself->fReadBuf.fOfs] == SLIM_SSL2_MT_ERROR) {
		/* error */
		iTSSL_DeleteSession(iself);
	}

	return SLIM_E_OK;
}

#endif /* SLIM_CONFIG_SSL_V2_SUPPORT */

#endif /* SLIM_CONFIG_USE_SSL */
