 /*
	nf_applog_http.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_APPLOG
#include <slim/private/nf/applog/nf_applog.h>
#include <slim/private/nf/applog/nf_applog_http.h>
#include <slim/nf/applog/nf_applog_peer.h>
#include <slim/nf/applog/pref0.h>

SLIM_API slim_int
TAppLogManager_SetAuthInfo(TAppLogManager *self, slim_char *in_user_id, slim_char *in_pass, slim_char *in_url)
{
	slim_int ret;
	slim_bool ok;
	slim_split_ss challenge, realm;
	TString user_id, pass;
	TURLString url;

	if (self == slim_nil || (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_PROGRESS) || (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_FINALIZE) || in_user_id == slim_nil || in_pass == slim_nil || in_url == slim_nil) {
		return SLIM_E_INVAL;
	}
	ret = SLIM_E_OK;
	user_id = pass = slim_nil;
	url = slim_nil;

	user_id = String_NewCS(in_user_id);
	if (user_id == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit;
	}
	pass = String_NewCS(in_pass);
	if (pass == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit;
	}
	url = URLString_NewCS(in_url);
	if (url == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit;
	}
	if (!TURLString_IsHTTP(url) && !TURLString_IsHTTPS(url)) {
		ret = SLIM_E_INVAL;
		goto exit;
	}
	challenge.s = realm.s = SLIM_T("");
	challenge.len = realm.len = 0;
	ok = HTTPStream_SetUserPass(self->fHTTPStreamClass, SLIM_HTTP_AUTH_TYPE_BASIC, SLIM_HTTP_AUTH_TARGET_PAGE,
								&challenge, &realm, user_id, pass, url, slim_nil/*host*/, -1/*port*/);
	if (ok) {
		ret = SLIM_E_OK;
	} else {
		ret = SLIM_E_NOMEM;
	}

exit:
	if (user_id != slim_nil) {
		TString_Delete(user_id);
	}
	if (pass != slim_nil) {
		TString_Delete(pass);
	}
	if (url != slim_nil) {
		TURLString_Delete(url);
	}
	return ret;
}

static slim_bool
AppLog_ServerCertConfirmCallback(TSSL in_ssl, slim_int in_verify_result, TCertList in_list, slim_opaque in_aux)
{
	TAppLogManagerSendContext ctx;
	iTAppLogManagerSendContext *iCtx;

	ctx = (TAppLogManagerSendContext)in_aux;
	iCtx = TAppLogManagerSendContext_Locate(ctx);
	iCtx->fFlag |= SLIM_APPLOG_MNGR_FLAG_SSL_SERVER_CERT_CALLBACKED;
	iCtx->fSSL = in_ssl;
	TAppLogManagerSendContext_Unlocate(ctx);
	return slim_true;
}

slim_int
TAppLogManager_DataSend(TAppLogManager *self, slim_int *out_sleep)
{
	slim_int result;
	iTAppLogManagerSendContext *iCtx;
	TSSLServerCertConfirmProc backup_proc;
	slim_opaque backup_aux;

	iCtx = TAppLogManagerSendContext_Lock(self->fCtx);

	/*Ugh! dirty trick. The aim of this code is overriting fServerCertConfirmProc of iTSSL
	that is created in TAppLogManager_DataSend.
	This is because error handling policy is different between widget player library and applog library.
	*/
	backup_proc = self->fHTTPStreamClass->fSSLConfirmProc;
	backup_aux = self->fHTTPStreamClass->fSSLConfirmAux;
	HTTPStream_SetSSLServerCertConfirmProc(self->fHTTPStreamClass, AppLog_ServerCertConfirmCallback, (slim_opaque)self->fCtx);

	if (iCtx->fFlag & SLIM_APPLOG_MNGR_FLAG_SSL_SERVER_CERT_CALLBACKED) {
		iCtx->fFlag &= ~SLIM_APPLOG_MNGR_FLAG_SSL_SERVER_CERT_CALLBACKED;
		/*The connection is closed when a server cert error occurs*/
		TSSL_ServerCertConfirm(iCtx->fSSL, SLIM_CERT_E_VERIFY, slim_false/*in_confirm. Reject the connection*/);
		iCtx->fSSL = slim_nil;
	}
	result = THTTPStream_SendRequest(iCtx->fHTTPStream, out_sleep);
	switch (result) {
	case SLIM_E_OK:
	case SLIM_E_WOULDBLOCK:
		*out_sleep = 0;
		break;
	case SLIM_E_IOSLEEP:
		break;
	default:
		*out_sleep = SLIM_INT_MAX;
		break;
	}

	HTTPStream_SetSSLServerCertConfirmProc(self->fHTTPStreamClass, backup_proc, backup_aux);
	TAppLogManagerSendContext_Unlock(self->fCtx);
	return result;
}

slim_int
TAppLogManager_ReceiveResponse(TAppLogManager *self, slim_int *out_sleep)
{
	slim_int result, len;
	iTAppLogManagerSendContext *iCtx;

	iCtx = TAppLogManagerSendContext_Lock(self->fCtx);
	result = THTTPStream_ReceiveResponse(iCtx->fHTTPStream, iCtx->fRecvBuf, SLIM_APPLOG_RECV_SIZE, &len, out_sleep);
	switch (result) {
	case SLIM_E_OK:
	case SLIM_E_WOULDBLOCK:
		*out_sleep = 0;
		break;
	case SLIM_E_IOSLEEP:
		break;
	default:
		*out_sleep = SLIM_INT_MAX;
		break;
	}
	TAppLogManagerSendContext_Unlock(self->fCtx);
	return result;
}

static slim_int
TAppLogManager_FetchSpecial_ReadOneBlockToPreSendBuffer(TAppLogManager *self, iTAppLogManagerSendContext *in_iCtx)
{
	slim_int remain, ret, offset, data_size;
	slim_byte *p;
	slim_bool ok;
	TAES aes;
	TAppLogBlockHeader header;

	ret = -1;
	/* Read one block from file and verify it. */
	p = TAppLogBuffer_Lock(self->fPreSendBuf);
	remain = self->fBlockSize;
	while (0 < remain) {
		ret = slimFileReadPeer(in_iCtx->fDesc, p, remain);
		if (ret <= 0) {
			break;
		}
		p += ret;
		remain -= ret;
	}
	TAppLogBuffer_Unlock(self->fPreSendBuf);
	if (ret < 0) {
		APPLOG_DP(("AppLog: ERROR: TAppLogManager_FetchSpecial_ReadOneBlockToPreSendBuffer: readPeer error"));
		return SLIM_E_GENERIC;
	} else if (ret == 0) {
		return SLIM_E_EOF;
	}
	ok = TAppLogManager_VerifyDigest(self, self->fPreSendBuf);
	if (!ok) {
		/*delete broken file*/
		in_iCtx->fFlag |= SLIM_APPLOG_SENDCTX_FLAG_FILE_TO_BE_DELETED;

		APPLOG_DP(("AppLog: ERROR: TAppLogManager_FetchSpecial_ReadOneBlockToPreSendBuffer: diget error"));
		return SLIM_E_GENERIC;
	}

	/*decrypt*/
	p = TAppLogBuffer_Lock(self->fPreSendBuf);
	p += SLIM_APPLOG_BLOCK_HEADER_SIZE;/*header is not encrypted*/
	TAES_SetKey(&aes, SLIM_APPLOG_AES_KEY, SLIM_APPLOG_AES_KEY_LEN);
	offset = 0;
	TAppLogManager_ReadBlockHeader(self, self->fPreSendBuf, &header);
	data_size = self->fBlockSize - SLIM_APPLOG_BLOCK_HEADER_SIZE - header.fAvailSize;
	while (offset < data_size) {
		TAES_Decrypt(&aes, p + offset, p + offset);
		offset += 16;
	}
	SLIM_ASSERT(offset == data_size);
	TAppLogBuffer_Unlock(self->fPreSendBuf);

	return SLIM_E_OK;
}

static slim_int
TAppLogManager_FetchSpecial_DeflatePreSendBuffer(TAppLogManager *self, iTAppLogManagerSendContext *in_iCtx)
{
	slim_int ret, flush;
	slim_byte *before_p, *after_p;
	z_stream *zs;

	zs = &in_iCtx->fZStream;

	if (in_iCtx->fDeflateFinished) {
		return SLIM_E_EOF;
	}

	after_p = TAppLogBuffer_Lock(self->fSendBuf);
	zs->next_out = after_p;
	zs->avail_out = self->fBlockSize;

	for (;;) {
		if (0 < zs->avail_in) {
			ret = SLIM_E_OK;
		} else {
			ret = TAppLogManager_FetchSpecial_ReadOneBlockToPreSendBuffer(self, in_iCtx);
		}
		if (ret == SLIM_E_GENERIC) {
			APPLOG_DP(("AppLog: ERROR: TAppLogManager_FetchSpecial_DeflatePreSendBuffer: fail to read one block to presend buffer"));
			goto exit;
		}
		before_p = TAppLogBuffer_Lock(self->fPreSendBuf);

		if (ret == SLIM_E_EOF) {
			zs->next_in = Z_NULL;
			zs->avail_in = 0;
			flush = Z_FINISH;
		} else {
			SLIM_ASSERT(ret == SLIM_E_OK);
			if (0 < zs->avail_in) {
				zs->next_in = before_p + self->fBlockSize - zs->avail_in;
			} else {
				zs->next_in = before_p;
				zs->avail_in = self->fBlockSize;
			}
			flush = Z_NO_FLUSH;
		}
		while (0 < zs->avail_in || flush == Z_FINISH) {
			ret = deflate(zs, flush);
			if (ret == Z_STREAM_END) {
				ret = SLIM_E_OK;
				in_iCtx->fDeflateFinished = slim_true;
				break;
			} else if (ret != Z_OK) {
				ret = SLIM_E_GENERIC;
				APPLOG_DP(("AppLog: ERROR: TAppLogManager_FetchSpecial_DeflatePreSendBuffer: deflate error"));
				break;
			} else {
				ret = SLIM_E_OK;
			}
			if (zs->avail_out == 0) {
				break;
			}
		}

		TAppLogBuffer_Unlock(self->fPreSendBuf);

		if (ret != SLIM_E_OK || zs->avail_out <= 0 || in_iCtx->fDeflateFinished) {
			break;
		}
	}

exit:
	TAppLogBuffer_Unlock(self->fSendBuf);

	in_iCtx->fSendingDataSize = self->fBlockSize - zs->avail_out;
	in_iCtx->fReadOffset = 0;

	return ret;
}

static slim_int
TAppLogManager_FetchSpecial_PrepareSendBuffer(TAppLogManager *self, iTAppLogManagerSendContext *in_iCtx)
{
	slim_int ret;
	slim_byte *before_p, *after_p;

	if (self->fPref.fChunkPost) {
		ret = TAppLogManager_FetchSpecial_DeflatePreSendBuffer(self, in_iCtx);
	} else {
		ret = TAppLogManager_FetchSpecial_ReadOneBlockToPreSendBuffer(self, in_iCtx);
		if (ret != SLIM_E_OK) {
			goto exit;
		}
		/*not chunk post. So, just copy it.*/
		before_p = TAppLogBuffer_Locate(self->fPreSendBuf);
		after_p = TAppLogBuffer_Locate(self->fSendBuf);
		slim_memcpy(after_p, before_p, self->fBlockSize);
		TAppLogBuffer_Unlocate(self->fSendBuf);
		TAppLogBuffer_Unlocate(self->fPreSendBuf);

		in_iCtx->fSendingDataSize = self->fBlockSize;
		in_iCtx->fReadOffset = 0;
		ret = SLIM_E_OK;
	}

exit:
	return ret;
}

static slim_bool
TAppLogManager_FetchSpecialFile_Measure(TAppLogManager *self, slim_int *out_wrote_len)
{
	slim_int file_size;
	iTAppLogManagerSendContext *iCtx;

	if (self->fPref.fChunkPost) {
		/*measured length is not used in the case of chunk post*/
		*out_wrote_len = 0;
		return slim_true;
	}
	iCtx = TAppLogManagerSendContext_Lock(self->fCtx);
	file_size = slimFileSizePeer(iCtx->fDesc);
	TAppLogManagerSendContext_Unlock(self->fCtx);

	if (file_size < 0) {
		APPLOG_DP(("AppLog: ERROR: TAppLogManager_FetchSpecialFile_Measure: cannot get file size"));
		return slim_false;
	} else {
		*out_wrote_len = file_size;
		return slim_true;
	}
}

static slim_bool
TAppLogManager_FetchSpecialFile(slim_opaque in_userdata, slim_char *in_buffer, slim_int in_buffer_len, slim_int *out_wrote_len, slim_bool in_write)
{
	slim_bool ok;
	slim_int min, remain_to_send, ret;
	slim_byte *p;
	TAppLogManager *self;
	iTAppLogManagerSendContext *iCtx;

	ok = slim_true;
	slim_memcpy(&self, in_userdata, sizeof(slim_opaque));

	if (in_write == slim_false) {
		/*measure phase*/
		return TAppLogManager_FetchSpecialFile_Measure(self, out_wrote_len);
	}

	iCtx = TAppLogManagerSendContext_Lock(self->fCtx);
	remain_to_send = iCtx->fSendingDataSize - iCtx->fReadOffset;
	if (remain_to_send <= 0) {
		/*There is no data to be sent. read data from file*/
		ret = TAppLogManager_FetchSpecial_PrepareSendBuffer(self, iCtx);
		if (ret == SLIM_E_GENERIC) {
			APPLOG_DP(("AppLog: ERROR: TAppLogManager_FetchSpecialFile: cannot read block buffer"));
			ok = slim_false;
			goto exit;
		} else if (ret == SLIM_E_EOF) {
			*out_wrote_len = 0;
			ok = slim_true;
			goto exit;
		} else {
			SLIM_ASSERT(ret == SLIM_E_OK);
			SLIM_ASSERT(iCtx->fReadOffset == 0);
			remain_to_send = iCtx->fSendingDataSize;
		}
	}

	min = SLIM_MIN(in_buffer_len, remain_to_send);
	p = TAppLogBuffer_Lock(self->fSendBuf);
	slim_memcpy(in_buffer, p + iCtx->fReadOffset, min);
	TAppLogBuffer_Unlock(self->fSendBuf);
	*out_wrote_len = min;
	iCtx->fReadOffset += min;

exit:
	TAppLogManagerSendContext_Unlock(self->fCtx);

	return ok;
}

static void
TAppLogManager_DeleteSpecialFile(slim_opaque in_userdata)
{
	TAppLogManager *self;

	slim_memcpy(&self, in_userdata, sizeof(slim_opaque));
	/*nothing to do*/
}

static slim_bool
zstream_init(z_stream *in_zs)
{
	in_zs->zalloc = Z_NULL;
	in_zs->zfree = Z_NULL;
	in_zs->opaque = Z_NULL;
	in_zs->next_in = in_zs->next_out = slim_nil;
	in_zs->avail_in = in_zs->avail_out = 0;
	if (deflateInit(in_zs, Z_DEFAULT_COMPRESSION) == Z_OK) {
		return slim_true;
	} else {
		return slim_false;
	}
}

static slim_int
TAppLogManager_SendContextInitialize(TAppLogManager *self, iTAppLogManagerSendContext *in_iCtx, TAppLogEntry *in_entry)
{
	slim_bool zstream_inited, ok;
	slim_char *s, *content_type;
	slim_int result, desc, len;
	slim_pix pix;
	TPostData post;
	iTHTTPStream *istream;

	post = slim_nil;
	zstream_inited = slim_false;

	slim_memset(in_iCtx, 0, sizeof(iTAppLogManagerSendContext));

	s = TString_Lock(in_entry->fLogFileName);
	desc = slimFileOpenPeer(s, SLIM_STREAM_READ);
	TString_Unlock(in_entry->fLogFileName);
	if (desc < 0) {
		APPLOG_DP(("AppLog: ERROR: TAppLogManager_SendContextInitialize: cannot open file"));
		result = SLIM_E_GENERIC;
		goto exit;
	}
	in_iCtx->fDesc = desc;

	result = slimFileSizePeer(desc);
	if (result < 0) {
		APPLOG_DP(("AppLog: ERROR: TAppLogManager_SendContextInitialize: cannot get size"));
		result = SLIM_E_GENERIC;
		goto exit;
	}
	SLIM_ASSERT(result == in_entry->fFileSizeCache);
	ok = TAppLogManager_VerifyLogFileSize(self, result);
	if (!ok) {
		slimFileClosePeer(desc);
		desc = -1;
		/*delete broken file*/
		s = TString_Lock(in_entry->fLogFileName);
		result = slimFileDeletePeer(s);
		if (result == SLIM_E_OK) {
			in_entry->fFileSizeCache = 0;
		}
		TString_Unlock(in_entry->fLogFileName);

		APPLOG_DP(("AppLog: ERROR: TAppLogManager_SendContextInitialize: filesize error"));
		result = SLIM_E_GENERIC;
		goto exit;
	}
	in_iCtx->fLogFileSize = result;
	in_iCtx->fZStream.total_in = result;

	in_iCtx->fReadOffset = 0;
	in_iCtx->fSendingDataSize = 0;
	in_iCtx->fDeflateFinished = slim_false;

	if (self->fPref.fChunkPost) {
		zstream_inited = zstream_init(&in_iCtx->fZStream);
		if (zstream_inited == slim_false) {
			result = SLIM_E_GENERIC;
			goto exit;
		}
	} else {
		zstream_inited = slim_false;
	}

	pix = HTTPStream_FindAuthInfoPix(self->fHTTPStreamClass, SLIM_HTTP_AUTH_TARGET_PAGE,
									 in_entry->fURL, slim_nil/*in_proxy_host*/, -1/*in_proxy_port*/,
									 slim_nil/*in_realm_ss*/, slim_nil/*out_pix*/);
	if (pix == slim_pix_nil) {
		APPLOG_DP(("AppLog: ERROR: TAppLogManager_SendContextInitialize: cannot find auth info"));
		result = SLIM_E_GENERIC;
		goto exit;
	}
	
	SLIM_ASSERT(in_iCtx->fHTTPStream == slim_nil);
	in_iCtx->fHTTPStream = HTTPStream_New(self->fHTTPStreamClass);
	if (in_iCtx->fHTTPStream == slim_nil) {
		APPLOG_DP(("AppLog: ERROR: TAppLogManager_SendContextInitialize: no mem"));
		result = SLIM_E_NOMEM;
		goto exit;
	}
	result = THTTPStream_CreateSimpleRequest(in_iCtx->fHTTPStream, SLIM_HTTP_METHOD_POST, in_entry->fURL,
											 slim_nil, SLIM_HTTP_VERSION_1_1,
											 SLIM_HTTP_CACHECONTROL_NORMAL, slim_false, 0);
	if (result != SLIM_E_OK) {
		APPLOG_DP(("AppLog: ERROR: TAppLogManager_SendContextInitialize: cannot create HTTP request"));
		goto exit;
	}
	ok = THTTPStream_AddHeaderLineSS(in_iCtx->fHTTPStream, SLIM_APPLOG_CUSTOM_HEADER, slim_strlen(SLIM_APPLOG_CUSTOM_HEADER));
	if (!ok) {
		goto exit;
	}
	if (self->fPref.fChunkPost) {
		istream = THTTPStream_Locate(in_iCtx->fHTTPStream);
		iTHTTPStream_SetPostChunked(istream, slim_true);
		THTTPStream_Unlocate(in_iCtx->fHTTPStream);
		content_type = SLIM_T("application/octet-stream\r\nContent-Encoding: deflate");/*Ugh! dirty trick for appending Content-Encoding*/
	} else {
		content_type = SLIM_T("application/octet-stream");
	}

	post = PostData_New(SLIM_POSTDATA_TYPE_ONDEMAND, SLIM_CONTENT_POST_MULTIPART);
	if (post == slim_nil) {
		result = SLIM_E_NOMEM;
		APPLOG_DP(("AppLog: ERROR: TAppLogManager_SendContextInitialize: no mem"));
		goto exit;
	}
	s = TString_Lock(in_entry->fId);
	len = TString_Length(in_entry->fId);
	result = TPostData_AppendSpecialFileData(post, s, len,
											 s, len,
											 content_type,
											 slim_strlen(content_type),
											 (slim_opaque)&self, TAppLogManager_FetchSpecialFile,
											 TAppLogManager_DeleteSpecialFile);
	TString_Unlock(in_entry->fId);
	if (result != SLIM_E_OK) {
		APPLOG_DP(("AppLog: ERROR: TAppLogManager_SendContextInitialize: TPostData_AppendSpecialFileData file error"));
		goto exit;
	}
	result = THTTPStream_SetPostData(in_iCtx->fHTTPStream, post);
	if (result != SLIM_E_OK) {
		APPLOG_DP(("AppLog: ERROR: TAppLogManager_SendContextInitialize: THTTPStream_SetPostData error"));
		goto exit;
	}
#ifdef SLIM_CONFIG_DEBUG
	s = TString_Locate(in_entry->fId);
	APPLOG_DP(("AppLog: INFO: TAppLogManager_SendContextInitialize: id=%s is prepared to send(chunked=%d)", s, self->fPref.fChunkPost));
	TString_Unlocate(in_entry->fId);
#endif
	result = SLIM_E_OK;

exit:
	if (post != slim_nil) {
		TPostData_Delete(post);
	}
	if (result != SLIM_E_OK) {
		if (0 <= desc ) {
			slimFileClosePeer(desc);
			in_iCtx->fDesc = -1;
		}
		in_iCtx->fLogFileSize = -1;
		in_iCtx->fZStream.total_in = 0;
		if (zstream_inited) {
			deflateEnd(&in_iCtx->fZStream);
		}
		if (in_iCtx->fHTTPStream != slim_nil) {
			THTTPStream_Delete(in_iCtx->fHTTPStream);
			in_iCtx->fHTTPStream = slim_nil;
		}
	}
	return result;
}

static void
TAppLogManager_SendContextFinalize(TAppLogManager *self)
{
	iTAppLogManagerSendContext *iCtx;
	TAppLogEntry *entry;
	slim_char *fname;
	slim_int ret;

	iCtx = TAppLogManagerSendContext_Lock(self->fCtx);

	if (0 <= iCtx->fDesc) {
		slimFileClosePeer(iCtx->fDesc);
		iCtx->fDesc = -1;
	}
	if (iCtx->fFlag & SLIM_APPLOG_SENDCTX_FLAG_FILE_TO_BE_DELETED) {
		entry = TAppLogManager_LogEntryLock(self, self->fSendingEntryPix);
		fname = TString_Lock(entry->fLogFileName);
		ret = slimFileDeletePeer(fname);
		if (ret == SLIM_E_OK) {
			entry->fFileSizeCache = 0;
		}
		TString_Unlock(entry->fLogFileName);
		TAppLogManager_LogEntryUnlock(self, self->fSendingEntryPix);
	}
	iCtx->fFlag = 0;

	if (self->fPref.fChunkPost) {
		deflateEnd(&iCtx->fZStream);
	}
	iCtx->fReadOffset = 0;
	iCtx->fSendingDataSize = 0;

	if (iCtx->fHTTPStream != slim_nil) {
		THTTPStream_Delete(iCtx->fHTTPStream);
		iCtx->fHTTPStream = slim_nil;
	}

	TAppLogManagerSendContext_Unlock(self->fCtx);
#ifdef SLIM_CONFIG_DEBUG
	{
		slim_char *id;

		entry = TAppLogManager_LogEntryLocate(self, self->fSendingEntryPix);
		id = TString_Locate(entry->fId);
		APPLOG_DP(("AppLog: INFO: TAppLogManager_SendContextFinalize: id=%s is finished to send", id));
		TString_Unlocate(entry->fId);
		TAppLogManager_LogEntryUnlocate(self, self->fSendingEntryPix);
	}
#endif
}

slim_int
TAppLogManager_SendInitialize(TAppLogManager *self, slim_pix in_entry_pix)
{
	slim_int result;
	TAppLogEntry *entry;
	iTAppLogManagerSendContext *iCtx;

	entry = TAppLogManager_LogEntryLock(self, in_entry_pix);
	iCtx = TAppLogManagerSendContext_Lock(self->fCtx);

	result = TAppLogManager_SendContextInitialize(self, iCtx, entry);
	if (result != SLIM_E_OK) {
		APPLOG_DP(("AppLog: ERROR: TAppLogManager_SendInitialize: send context initialize error"));
	}

	TAppLogManagerSendContext_Unlock(self->fCtx);
	TAppLogManager_LogEntryUnlock(self, in_entry_pix);
	return result;
}

void
TAppLogManager_SendFinalize(TAppLogManager *self)
{
	TAppLogManager_SendContextFinalize(self);
}

#else
typedef slim_int avoid_compile_error;

#endif /* SLIM_CONFIG_USE_APPLOG */
