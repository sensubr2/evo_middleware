 /*
	nf_applog_buffer.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_APPLOG
#include <slim/private/nf/applog/nf_applog.h>
#include <slim/nf/applog/nf_applog_peer.h>

static void
TAppLogManager_CalcBufferDigest(TAppLogManager *self, slim_byte *in_p, slim_byte *out_digest)
{
	TMD5 ctx;
	TMD5_Initialize(&ctx);
	TMD5_Update(&ctx, in_p, SLIM_APPLOG_BLOCK_HEADER_SIZE_EXCEPT_DIGEST);
	TMD5_Update(&ctx, in_p + SLIM_APPLOG_BLOCK_HEADER_SIZE, self->fBlockSize - SLIM_APPLOG_BLOCK_HEADER_SIZE);
	TMD5_Finalize(&ctx, out_digest);
}

slim_bool
TAppLogManager_VerifyDigest(TAppLogManager *self, TAppLogBuffer in_buf)
{
	slim_int cmp;
	slim_byte *p;
	slim_byte digest[SLIM_CRYPT_MD5_DIGESTSIZE];

	p = TAppLogBuffer_Locate(in_buf);
	TAppLogManager_CalcBufferDigest(self, p, digest);
	cmp = slim_memcmp(digest, p + SLIM_APPLOG_BLOCK_HEADER_SIZE_EXCEPT_DIGEST, SLIM_CRYPT_MD5_DIGESTSIZE);
	TAppLogBuffer_Unlocate(in_buf);
	if (cmp == 0) {
		return slim_true;
	} else {
		APPLOG_DP(("AppLog: ERROR: TAppLogManager_VerifyDigest: digest error"));
		return slim_false;
	}
}

slim_bool
TAppLogManager_VerifyLogFileSize(TAppLogManager *self, slim_int in_file_size)
{
	if (in_file_size <= 0) {
		return slim_false;
	}
	return ((in_file_size) % (self->fBlockSize) == 0);
}

slim_int
TAppLogManager_ReadBlockBuffer(TAppLogManager *self, TAppLogEntry *in_entry)
{
	slim_bool ok;
	slim_byte *p;
	slim_char *fname;
	slim_int desc, ret, file_size, remain, seekp;

	ret = SLIM_E_OK;
	fname = TString_Lock(in_entry->fLogFileName);
	desc = slimFileOpenPeer(fname, SLIM_STREAM_READ);
	TString_Unlock(in_entry->fLogFileName);
	if (desc < 0) {
		ret = SLIM_E_NOTFOUND;
		goto exit;
	}
	file_size = slimFileSizePeer(desc);
	if (file_size < 0) {
		ret = SLIM_E_GENERIC;
		goto exit;
	}
	in_entry->fFileSizeCache = file_size;
	ok = TAppLogManager_VerifyLogFileSize(self, file_size);
	if (!ok) {
		slimFileClosePeer(desc);
		desc = -1;
		/*delete broken file*/
		fname = TString_Lock(in_entry->fLogFileName);
		ret = slimFileDeletePeer(fname);
		if (ret == SLIM_E_OK) {
			in_entry->fFileSizeCache = 0;
		}
		TString_Unlock(in_entry->fLogFileName);

		ret = SLIM_E_GENERIC;
		goto exit;
	}
	/*read last block in log file*/
	if (file_size >= self->fBlockSize) {
		seekp = file_size - self->fBlockSize;
		if (0 < seekp) {
			ret = slimFileSeekPeer(desc, seekp, SLIM_SEEK_SET);
		} else {
			ret = SLIM_E_OK;
		}
		if (ret < 0) {
			ret = SLIM_E_GENERIC;
			goto exit;
		}
		in_entry->fFlag |= SLIM_APPLOG_ENTRY_FLAG_FILE_COPY;
	}
	
	remain = self->fBlockSize;
	p = TAppLogBuffer_Lock(in_entry->fBlockBuf);
	while (0 < remain) {
		ret = slimFileReadPeer(desc, p, remain);
		if (ret <= 0) {
			break;
		}
		p += ret;
		remain -= ret;
	}
	TAppLogBuffer_Unlock(in_entry->fBlockBuf);
	if (ret < 0) {
		goto exit;
	}

	ok = TAppLogManager_VerifyDigest(self, in_entry->fBlockBuf);
	if (ok) {
		ret = SLIM_E_OK;
	} else {
		slimFileClosePeer(desc);
		desc = -1;
		/*delete broken file*/
		fname = TString_Lock(in_entry->fLogFileName);
		ret = slimFileDeletePeer(fname);
		if (ret == SLIM_E_OK) {
			in_entry->fFileSizeCache = 0;
		}
		TString_Unlock(in_entry->fLogFileName);

		ret = SLIM_E_GENERIC;
	}

exit:
	if (desc >= 0) {
		slimFileClosePeer(desc);
	}
	return ret;
}

static slim_int
TAppLogManager_WriteBlockBuffer(TAppLogManager *self, TAppLogEntry *in_entry)
{
	slim_char *fname;
	slim_byte *p;
	slim_int desc, ret, remain, seekp, file_size;
	slim_byte digest[SLIM_CRYPT_MD5_DIGESTSIZE];

	fname = TString_Lock(in_entry->fLogFileName);
	desc = slimFileOpenPeer(fname, SLIM_STREAM_WRITE|SLIM_STREAM_CREATE);
	TString_Unlock(in_entry->fLogFileName);
	if (desc < 0) {
		return SLIM_E_GENERIC;
	}
	file_size = slimFileSizePeer(desc);
	if (0 <= file_size) {
		if (in_entry->fMaxSize < file_size + self->fBlockSize) {
			slimFileClosePeer(desc);
			return SLIM_E_APPLOG_LOGFILE_FULL;
		}
		if (in_entry->fAlertSize < file_size + self->fBlockSize) {
			TAppLogManager_RequestUpdate(self, SLIM_APPLOG_REQUEST_UPDATE_BY_ALERT_SIZE_OVER);
		}
		in_entry->fFileSizeCache = file_size;
	} else {
		slimFileClosePeer(desc);
		return SLIM_E_GENERIC;
	}
	if (in_entry->fFlag & SLIM_APPLOG_ENTRY_FLAG_FILE_COPY) {
		in_entry->fFlag &= ~SLIM_APPLOG_ENTRY_FLAG_FILE_COPY;
		/*overwrite last block in file*/
		seekp = file_size - self->fBlockSize;
		if (0 < seekp) {
			ret = slimFileSeekPeer(desc, seekp, SLIM_SEEK_SET);
		} else {
			ret = SLIM_E_OK;
		}
	} else {
		/*append data*/
		ret = slimFileSeekPeer(desc, 0, SLIM_SEEK_END);
		if (0 <= ret) {
			in_entry->fFileSizeCache += self->fBlockSize;
		}
	}
	if (ret < 0) {
		slimFileClosePeer(desc);
		return SLIM_E_GENERIC;
	}
	p = TAppLogBuffer_Lock(in_entry->fBlockBuf);
	TAppLogManager_CalcBufferDigest(self, p, digest);
	slim_memcpy(p + SLIM_APPLOG_BLOCK_HEADER_SIZE_EXCEPT_DIGEST, digest, SLIM_CRYPT_MD5_DIGESTSIZE);

	remain = self->fBlockSize;
	while(0 < remain) {
		ret = slimFileWritePeer(desc, p, remain);
		if (ret < 0) {
			break;
		}
		p += ret;
		remain -= ret;
	}
	slimFileClosePeer(desc);
	TAppLogBuffer_Unlock(in_entry->fBlockBuf);

	if (ret < 0) {
		/*delete broken log file*/
		fname = TString_Lock(in_entry->fLogFileName);
		ret = slimFileDeletePeer(fname);
		if (ret == SLIM_E_OK) {
			in_entry->fFileSizeCache = 0;
		}
		TString_Unlock(in_entry->fLogFileName);
		return SLIM_E_GENERIC;
	} else {
		return SLIM_E_OK;
	}
}

static void
TAppLogManager_WriteBlockHeader(TAppLogManager *self, TAppLogBuffer in_buf, TAppLogBlockHeader *in_header)
{
	slim_byte *p;
	p = TAppLogBuffer_Locate(in_buf);
	SLIM_POKE_32_BE_UA(p, in_header->fMagicNumber);
	p += 4;
	SLIM_POKE_32_BE_UA(p, in_header->fVersion);
	p += 4;
	SLIM_POKE_32_BE_UA(p, in_header->fItemNum);
	p += 4;
	SLIM_POKE_32_BE_UA(p, in_header->fNextSeqNum);
	p += 4;
	SLIM_POKE_32_BE_UA(p, in_header->fWriteOffset);
	p += 4;
	SLIM_POKE_32_BE_UA(p, in_header->fAvailSize);
	p += 4;
	slim_memcpy(p, in_header->fDigest, SLIM_CRYPT_MD5_DIGESTSIZE);

	TAppLogBuffer_Unlocate(in_buf);
}

void
TAppLogManager_ReadBlockHeader(TAppLogManager *self, TAppLogBuffer in_buf, TAppLogBlockHeader *out_header)
{
	slim_byte *p;
	p = TAppLogBuffer_Locate(in_buf);
	out_header->fMagicNumber = SLIM_PEEK_32_BE_UA(p);
	p += 4;
	out_header->fVersion = SLIM_PEEK_32_BE_UA(p);
	p += 4;
	out_header->fItemNum = SLIM_PEEK_32_BE_UA(p);
	p += 4;
	out_header->fNextSeqNum = SLIM_PEEK_32_BE_UA(p);
	p += 4;
	out_header->fWriteOffset = SLIM_PEEK_32_BE_UA(p);
	p += 4;
	out_header->fAvailSize = SLIM_PEEK_32_BE_UA(p);
	p += 4;
	slim_memcpy(out_header->fDigest, p, SLIM_CRYPT_MD5_DIGESTSIZE);

	TAppLogBuffer_Unlocate(in_buf);
}

static void
TAppLogBlockHeader_Tidy(TAppLogBlockHeader *self, slim_int in_block_size)
{
	self->fMagicNumber = SLIM_APPLOG_MAGIC_NUMBER;
	self->fVersion = SLIM_APPLOG_VERSION;
	self->fItemNum = 0;
	self->fNextSeqNum = 0;
	self->fWriteOffset = SLIM_APPLOG_BLOCK_HEADER_SIZE;
	self->fAvailSize = in_block_size - SLIM_APPLOG_BLOCK_HEADER_SIZE;
	slim_memset(self->fDigest, 0, SLIM_CRYPT_MD5_DIGESTSIZE);
}

void
TAppLogManager_BlockBufferTidy(TAppLogManager *self, TAppLogBuffer in_buf)
{
	slim_byte *p;
	slim_int next_seq_num;
	TAppLogBlockHeader header;

	TAppLogManager_ReadBlockHeader(self, in_buf, &header);
	next_seq_num = header.fNextSeqNum;
	p = TAppLogBuffer_Locate(in_buf);
	slim_memset(p, 0, self->fBlockSize);
	TAppLogBuffer_Unlocate(in_buf);
	TAppLogBlockHeader_Tidy(&header, self->fBlockSize);
	header.fNextSeqNum = next_seq_num;
	TAppLogManager_WriteBlockHeader(self, in_buf, &header);
}

slim_pix
TAppLogManager_FindLogEntryById(TAppLogManager *self, TString in_id)
{
	slim_pix pix;
	slim_bool ok;
	TAppLogEntry *entry;

	pix = TAppLogManager_FirstChild(self, self->fLogEntryRoot);
	while (pix != slim_pix_nil) {
		entry = TAppLogManager_LogEntryLocate(self, pix);
		ok = TString_EqualTS(in_id, entry->fId);
		TAppLogManager_LogEntryUnlocate(self, pix);
		if (ok) {
			return pix;
		}
		pix = TAppLogManager_Next(self, pix);
	}
	return slim_pix_nil;
}

static slim_int
TAppLogManager_WriteLogToBlockBuffer(TAppLogManager *self, TAppLogQueueItem *in_item, slim_int *out_seq_num)
{
	slim_pix pix;
	slim_int log_size, offset;
	slim_byte *p, *value_p;
	TAppLogBlockHeader header;
	TAES aes;
	TAppLogEntry *entry;

	pix = TAppLogManager_FindLogEntryById(self, in_item->fId);
	if (pix == slim_pix_nil) {
#ifdef SLIM_CONFIG_DEBUG
		slim_char *id = TString_Locate(in_item->fId);
		APPLOG_DP(("AppLog: ERROR: TAppLogManager_WriteLogToBlockBuffer: id=%s is not registered. So it's ignored.", id));
		TString_Unlocate(in_item->fId);
#endif
		return SLIM_E_GENERIC;
	}
	entry = TAppLogManager_LogEntryLock(self, pix);
	TAppLogManager_ReadBlockHeader(self, entry->fBlockBuf, &header);
	TAES_SetKey(&aes, SLIM_APPLOG_AES_KEY, SLIM_APPLOG_AES_KEY_LEN);

	log_size = SLIM_ROUNDUP_P2(SLIM_APPLOG_RECORD_HEADER_SIZE + in_item->fValueLen, SLIM_APPLOG_AES_SIZE);
	if (header.fAvailSize < log_size) {
		TAppLogManager_LogEntryUnlock(self, pix);
		return SLIM_E_APPLOG_BLOCKBUF_FULL;
	}
	p = TAppLogBuffer_Locate(entry->fBlockBuf);
	p += header.fWriteOffset;
	/*write log header*/
	SLIM_POKE_16_BE_UA(p, log_size);
	SLIM_POKE_32_BE_UA(p + 2, in_item->fTime.day);
	SLIM_POKE_32_BE_UA(p + 6, in_item->fTime.msec);
	SLIM_POKE_32_BE_UA(p + 10, header.fNextSeqNum);
	if (out_seq_num) {
		*out_seq_num = header.fNextSeqNum;
	}
	SLIM_POKE_16_BE_UA(p + 14, in_item->fValueLen);
	/*write log body*/
	value_p = slim_handle_locate(in_item->fValue);
	slim_memcpy(p + 16, value_p, in_item->fValueLen);
	slim_handle_unlocate(in_item->fValue);
	TAppLogBuffer_Unlocate(entry->fBlockBuf);
	/*encrypt*/
	p = TAppLogBuffer_Locate(entry->fBlockBuf);
	p += header.fWriteOffset;
	offset = 0;
	while (offset < log_size) {
		TAES_Encrypt(&aes, p + offset, p + offset);
		offset += 16;
	}
	SLIM_ASSERT(offset == log_size);
	TAppLogBuffer_Unlocate(entry->fBlockBuf);

	/*update header*/
	header.fAvailSize -= log_size;
	header.fWriteOffset += log_size;
	header.fItemNum++;
	header.fNextSeqNum++;
	TAppLogManager_WriteBlockHeader(self, entry->fBlockBuf, &header);
	TAppLogManager_LogEntryUnlock(self, pix);

	return SLIM_E_OK;
}

static void
TAppLogManager_NotifyDebugInfo_GetLog(TAppLogManager *self)
{
	TAppLogNotifyDebugInfo info;

	if (self->fNotifyDebugInfoCallback == slim_nil) {
		return;
	}
	if (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_FINALIZE) {
		return;
	}
	info.fType = SLIM_APPLOG_DEBUG_INFO_GETLOG;
	(*self->fNotifyDebugInfoCallback)(&info);
}

static void
TAppLogManager_NotifyDebugInfo_WriteLogToBuffer(TAppLogManager *self, TAppLogQueueItem *in_item, slim_int in_seq_num)
{
	TAppLogNotifyDebugInfo info;

	if (self->fNotifyDebugInfoCallback == slim_nil) {
		return;
	}
	if (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_FINALIZE) {
		return;
	}
	info.fType = SLIM_APPLOG_DEBUG_INFO_WRITELOG_TO_BUFFER;
	info.fItem = in_item;
	info.fSeqNum = in_seq_num;
	(*self->fNotifyDebugInfoCallback)(&info);
}

static void
TAppLogManager_NotifyDebugInfo_BufferToFile(TAppLogManager *self, slim_bool in_is_last_block_copy_of_file)
{
	TAppLogNotifyDebugInfo info;

	if (self->fNotifyDebugInfoCallback == slim_nil) {
		return;
	}
	if (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_FINALIZE) {
		return;
	}
	info.fType = SLIM_APPLOG_DEBUG_INFO_BUFFER_TO_FILE;
	info.fIsLastBlockCopyOfFile = in_is_last_block_copy_of_file;
	(*self->fNotifyDebugInfoCallback)(&info);
}

static slim_int
TAppLogManager_WriteLog_FlushBuffer(TAppLogManager *self, TString in_id)
{
	slim_pix pix;
	slim_int ret, current_tick, tick_diff;
	TAppLogEntry *entry;
	slim_bool is_copy_of_file, request;

	pix = TAppLogManager_FindLogEntryById(self, in_id);
	SLIM_ASSERT(pix != slim_pix_nil);

	entry = TAppLogManager_LogEntryLock(self, pix);
	is_copy_of_file = (entry->fFlag & SLIM_APPLOG_ENTRY_FLAG_FILE_COPY);
	ret = TAppLogManager_WriteBlockBuffer(self, entry);
	if (ret == SLIM_E_APPLOG_LOGFILE_FULL) {
		request = slim_true;
		ret = SLIM_E_OK;
		if (entry->fSleepConnect) {
			current_tick = slimGetTickCount();
			tick_diff = current_tick - entry->fSleepConnectTick;
			if (SLIM_APPLOG_SLEEPCONNECT_INTERVAL_MS > tick_diff) {
				request = slim_false;
			}
		}
		if (request) {
			TAppLogManager_RequestUpdate(self, SLIM_APPLOG_REQUEST_UPDATE_BY_MAX_SIZE);
			ret = SLIM_E_WOULDBLOCK;
		}
	} else if (ret == SLIM_E_OK) {
		TAppLogManager_NotifyDebugInfo_BufferToFile(self, is_copy_of_file);
		TAppLogManager_BlockBufferTidy(self, entry->fBlockBuf);
		ret = SLIM_E_WOULDBLOCK;
	} else {
		/*error*/
		ret = SLIM_E_GENERIC;
	}

	TAppLogManager_LogEntryUnlock(self, pix);
	return ret;
}

/*
	Move log item from queue to block buffer
	@ret  SLIM_E_OK : All queue item is moved from queue to block buffer
	         SLIM_E_WOULDBLOCK : Some items may remain in queue
			 SLIM_E_GENERIC : Error
*/
slim_int
TAppLogManager_WriteLog(TAppLogManager *self, slim_bool in_flush)
{
	slim_int ret, seq_num;
	slim_bool ok;
	TAppLogQueueItem item;

	for (;;) {
		ok = TAppLogQueue_GetItem(&self->fQueue, &item);
		if (!ok) {
			/* no item in Queue */
			ret = SLIM_E_OK;
			break;
		}
		ret = TAppLogManager_WriteLogToBlockBuffer(self, &item, &seq_num);
		switch (ret) {
		case SLIM_E_APPLOG_BLOCKBUF_FULL: 
			ok = TAppLogQueue_RemandItem(&self->fQueue, &item);
			SLIM_ASSERT(ok != slim_false);
			if (in_flush) {
				ret = TAppLogManager_WriteLog_FlushBuffer(self, item.fId);
			} else {
				ret = SLIM_E_OK;
			}
			goto exit;
		case SLIM_E_OK:/*successfully written*/
			TAppLogManager_NotifyDebugInfo_GetLog(self);
			TAppLogManager_NotifyDebugInfo_WriteLogToBuffer(self, &item, seq_num);
			TAppLogQueue_TidyItem(&self->fQueue, &item);
			break;
		case SLIM_E_GENERIC:/*not registered id. Just ignore the log*/
			TAppLogManager_NotifyDebugInfo_GetLog(self);
			TAppLogQueue_TidyItem(&self->fQueue, &item);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
exit:
	return ret;
}

static void
TAppLogManager_NotifyDebugInfo_PutLog(TAppLogManager *self, TAppLogQueueItem *in_item)
{
	TAppLogNotifyDebugInfo info;

	if (self->fNotifyDebugInfoCallback == slim_nil) {
		return;
	}
	if (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_FINALIZE) {
		return;
	}

	info.fType = SLIM_APPLOG_DEBUG_INFO_PUTLOG;
	info.fItem = in_item;
	(*self->fNotifyDebugInfoCallback)(&info);
}

SLIM_API slim_int
TAppLogManager_PutLog(TAppLogManager *self, slim_char *in_id, slim_byte *in_value, slim_int in_value_len)
{
	slim_bool ok;
	slim_int ret;
	slim_byte *p;
	TAppLogQueueItem item;

	if (self == slim_nil || (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_PROGRESS) || (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_FINALIZE) || in_id == slim_nil || in_value == slim_nil || in_value_len <= 0) {
		return SLIM_E_INVAL;
	}
	slim_memset(&item, 0, sizeof(TAppLogQueueItem));

	ok = TAppLogQueue_CheckAvailSize(&self->fQueue, in_id, in_value_len);
	if (!ok) {
		return SLIM_E_APPLOG_QUEUE_FULL;
	}
	item.fId = String_NewCS(in_id);
	if (item.fId == slim_nil) {
		return SLIM_E_NOMEM;
	}
	ok = slim_time_currenttime(&item.fTime);
	if (!ok) {
		ret = SLIM_E_GENERIC;
		goto error;
	}
	item.fValue = slim_handle_alloc(in_value_len);
	if (item.fValue == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto error;
	}
	p = TAppLogBuffer_Locate(item.fValue);
	slim_memcpy(p, in_value, in_value_len);
	TAppLogBuffer_Unlocate(item.fValue);
	item.fValueLen = in_value_len;

	ok = TAppLogQueue_PostItem(&self->fQueue, &item);
	if (!ok) {
		ret = SLIM_E_NOMEM;
		goto error;
	}
	TAppLogManager_Wakeup(self);

	TAppLogManager_NotifyDebugInfo_PutLog(self, &item);

	return SLIM_E_OK;

error:
	TString_Delete(item.fId);
	if (item.fValue != slim_nil) {
		slim_handle_free(item.fValue);
	}
	return ret;
}

/*
 *@ret SLIM_E_GENERIC When all challenge to write block buffer fails
          SLIM_E_OK At least one writing succeed
 */
slim_int
TAppLogManager_FlushAllBuffer(TAppLogManager *self)
{
	slim_bool is_copy_of_file;
	slim_pix pix;
	slim_int ret, final_ret;
	TAppLogEntry *entry;

	final_ret = SLIM_E_GENERIC;
	pix = TAppLogManager_FirstChild(self, self->fLogEntryRoot);
	while (pix != slim_pix_nil) {
		entry = TAppLogManager_LogEntryLock(self, pix);
		is_copy_of_file = (entry->fFlag & SLIM_APPLOG_ENTRY_FLAG_FILE_COPY);
		ret = TAppLogManager_WriteBlockBuffer(self, entry);
		if (ret == SLIM_E_OK) {
			TAppLogManager_NotifyDebugInfo_BufferToFile(self, is_copy_of_file);
			TAppLogManager_BlockBufferTidy(self, entry->fBlockBuf);
		}
		TAppLogManager_LogEntryUnlock(self, pix);
		if (ret == SLIM_E_OK || ret == SLIM_E_APPLOG_LOGFILE_FULL) {
			final_ret = SLIM_E_OK;
		}
		pix = TAppLogManager_Next(self, pix);
	}
	return final_ret;
}

#define NF_APPLOG_BUFFER_TEST
#include <libnf/applog/test/nf_applog_buffer_test.c>
#undef NF_APPLOG_BUFFER_TEST

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_APPLOG */
