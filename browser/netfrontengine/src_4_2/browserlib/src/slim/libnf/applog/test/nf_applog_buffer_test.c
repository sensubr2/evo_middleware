/*
	nf_applog_buffer_test.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <assert.h>
#include <slim/slim.h>

#ifdef NF_APPLOG_BUFFER_TEST

#include <slim/private/nf/applog/nf_applog.h>
#include <slim/nf/applog/nf_applog.h>
#include <slim/private/nf/applog/nf_applog_test.h>

void
TAppLogManager_AddDummyLogEntry(TAppLogManager *self)
{	
	slim_int ret;
	slim_char *xml = SLIM_T(
		"<log>"
		"<entry id=\"widget\">"
		"<url>"
		HTTP_TEST_POST_URL
		"</url>"
		"</entry>"
		"</log>"
		);
	ret = TAppLogManager_AddPreferenceXML(self, xml, slim_strlen(xml));
	assert(ret == SLIM_E_OK);
}

/*
  Read QueueItem from in_buf. The item number is indicated by in_seq.
 */
slim_bool
read_item_from_buffer(TAppLogBuffer in_buf, slim_int in_target,TAppLogQueueItem *out_item, slim_bool in_decrypt, slim_int *out_seq)
{
	slim_byte *p, log_header[SLIM_APPLOG_RECORD_HEADER_SIZE], *value;
	TAES aes;
	slim_int seq, i, log_size, value_len, offset;
	slim_time time;

	p = TAppLogBuffer_Lock(in_buf);
	p += SLIM_APPLOG_BLOCK_HEADER_SIZE;
	for (i = 0;; i++) {
		TAES_SetKey(&aes, SLIM_APPLOG_AES_KEY, SLIM_APPLOG_AES_KEY_LEN);
		if (in_decrypt) {
			TAES_Decrypt(&aes, p, log_header);
		} else {
			slim_memcpy(log_header, p, 16);
		}
		log_size = SLIM_PEEK_16_BE_UA(log_header);
		assert((log_size % 16)== 0);
		if (i == in_target) {
			time.day = SLIM_PEEK_32_BE_UA(log_header + 2);
			time.msec = SLIM_PEEK_32_BE_UA(log_header + 6);
			seq = SLIM_PEEK_32_BE_UA(log_header + 10);
			if (out_seq) {
				*out_seq = seq;
			}
			value_len = SLIM_PEEK_16_BE_UA(log_header + 14);
			out_item->fTime = time;
			out_item->fId = String_NewCS(TEST_LOG_ID);
			out_item->fValueLen = value_len;
			value = slim_memory_alloc(SLIM_ROUNDUP_P2(value_len, SLIM_APPLOG_AES_SIZE));
			offset = 0;
			p += SLIM_APPLOG_RECORD_HEADER_SIZE;
			if (in_decrypt) {
				while (offset < value_len) {
					TAES_Decrypt(&aes, p, value + offset);
					p += SLIM_APPLOG_AES_SIZE;
					offset += SLIM_APPLOG_AES_SIZE;
				}
			} else {
				slim_memcpy(value, p, value_len);
			}
			out_item->fValue = slim_handle_alloc(out_item->fValueLen);
			slim_memcpy(slim_handle_lock(out_item->fValue), value, value_len);
			slim_handle_unlock(out_item->fValue);
			slim_memory_free(value);
			break;
		} else {
			p += log_size;
		}
	}
	

	TAppLogBuffer_Unlock(in_buf);
	return slim_true;
}

#ifdef SLIM_APPLOG_USE_UNITTEST

static THTTPStreamClass gHttpStreamClass;
static TSSLClass gSSLClass;
/*
  Utility function for static function
 */
slim_int
TAppLogManager_WriteBlockBuffer_Export(TAppLogManager *self, TAppLogEntry *in_entry)
{
	return TAppLogManager_WriteBlockBuffer(self, in_entry);
}

static void
Wakeup(slim_opaque in_aux)
{
	/*dummy*/
}

slim_bool TAppLogQueueItem_IsSameX(TAppLogQueueItem *dest, TAppLogQueueItem *src, slim_bool);

/*
  Call TAppLogManager_WriteBlockBuffer many times.
  Tested function
  -TAppLogManager_ReadBlockBuffer
  -TAppLogManager_WriteBlockBuffer
*/
static void
test_applog_static_function4(TAppLogManager *self)
{
	slim_int ret;
	TAppLogQueueItem item;
	TString ts;
	slim_pix pix;
	TAppLogEntry *entry;
	slim_byte *original_data;
	slim_int test_count = 10, i;

	/*find log entry*/
	ts = String_NewCS(TEST_LOG_ID);
	pix = TAppLogManager_FindLogEntryById(self, ts);
	TString_Delete(ts);
	assert(pix != slim_pix_nil);
	entry = TAppLogManager_LogEntryLock(self, pix);

	for (i = 0; i < test_count; i++) {
		/*add one item*/
		test_applog_queue_make_one_itemX(&item, 10, 25);
		TString_Delete(item.fId);
		item.fId = String_NewCS(TEST_LOG_ID);
		ret = TAppLogManager_WriteLogToBlockBuffer(self, &item, slim_nil);
		assert(ret == SLIM_E_OK);
		TAppLogQueue_TidyItem(&self->fQueue, &item);

 		/*write buffer to file.*/
		ret = TAppLogManager_WriteBlockBuffer(self, entry);
		assert(ret == SLIM_E_OK);
		/*save buffer contents in memory*/
		original_data = slim_memory_alloc(self->fBlockSize);
		slim_memcpy(original_data, slim_handle_lock(entry->fBlockBuf), self->fBlockSize);
		slim_handle_unlock(entry->fBlockBuf);
		/*tidy log entry*/
		TAppLogManager_BlockBufferTidy(self, entry->fBlockBuf);
		/*read buffer from file to log entry*/
		ret = TAppLogManager_ReadBlockBuffer(self, entry);
		assert(ret == SLIM_E_OK);
		/*compare saved content and read content */
		ret = slim_memcmp(original_data, slim_handle_lock(entry->fBlockBuf), self->fBlockSize);
		assert(ret == 0);
		slim_handle_unlock(entry->fBlockBuf);
		slim_memory_free(original_data);
	}
	TAppLogManager_LogEntryUnlock(self, pix);
}

/*
  in_add_item_by_put :
	  !silm_false: Use TAppLogManager_PutLog
	  slim_false: Use TAppLogManager_WriteLogToBlockBuffer
 */
static void
test_applog_static_function3(TAppLogManager *self, slim_bool in_add_item_by_put)
{
	slim_bool ok;
	slim_int ret, log_size, next_seq_num;
	TAppLogQueueItem item, item2;
	TString ts;
	slim_pix pix;
	TAppLogEntry *entry;
	TAppLogBlockHeader header;
	slim_byte *original_data;

	/*find log entry*/
	ts = String_NewCS(TEST_LOG_ID);
	pix = TAppLogManager_FindLogEntryById(self, ts);
	TString_Delete(ts);
	assert(pix != slim_pix_nil);
	entry = TAppLogManager_LogEntryLock(self, pix);

	next_seq_num = log_size = 0;

	for (;;) {
		if (!in_add_item_by_put) {
			/*add one item*/
			test_applog_queue_make_one_itemX(&item, 10, 25);
			TString_Delete(item.fId);
			item.fId = String_NewCS(TEST_LOG_ID);
			ret = TAppLogManager_WriteLogToBlockBuffer(self, &item, slim_nil);
			if (ret != SLIM_E_OK) {
				/*
				  block buffer is full.
				  Flush buffer
				  SLIM_E_NOMEM means buffer is full
				 */
				assert(ret == SLIM_E_APPLOG_BLOCKBUF_FULL);

				/*tidy overflow item*/
				TAppLogQueue_TidyItem(&self->fQueue, &item);
				
				/*write buffer to file.*/
				ret = TAppLogManager_WriteBlockBuffer(self, entry);
				assert(ret == SLIM_E_OK);
				/*save buffer contents*/
				original_data = slim_memory_alloc(self->fBlockSize);
				slim_memcpy(original_data, slim_handle_lock(entry->fBlockBuf), self->fBlockSize);
				slim_handle_unlock(entry->fBlockBuf);
				/*tidy log entry*/
				TAppLogManager_BlockBufferTidy(self, entry->fBlockBuf);
				/*read buffer from file to log entry*/
				ret = TAppLogManager_ReadBlockBuffer(self, entry);
				assert(ret == SLIM_E_OK);
				/*compare */
				ret = slim_memcmp(original_data, slim_handle_lock(entry->fBlockBuf), self->fBlockSize);
				assert(ret == 0);
				slim_handle_unlock(entry->fBlockBuf);
				slim_memory_free(original_data);
				break;
			}
		} else {
			/*add one item by PutLog()*/
			test_applog_queue_make_one_itemX(&item, 10, 25);
			TString_Delete(item.fId);
			item.fId = String_NewCS(TEST_LOG_ID);
			ret = TAppLogManager_PutLog(self, TString_Lock(item.fId), slim_handle_lock(item.fValue), item.fValueLen);
			assert(ret == SLIM_E_OK);
			TString_Unlock(item.fId);
			slim_handle_unlock(item.fValue);
			ret = TAppLogManager_WriteLog(self, slim_true/*flush*/);
			assert(ret == SLIM_E_OK || ret == SLIM_E_WOULDBLOCK);
			if (ret == SLIM_E_WOULDBLOCK) {
				TAppLogQueue_TidyItem(&self->fQueue, &item);
				break;
			}
		}
		/*Check the log item is written into block buffer correctly */
		TAppLogManager_ReadBlockHeader(self, entry->fBlockBuf, &header);
		assert(header.fMagicNumber == SLIM_APPLOG_MAGIC_NUMBER);
		assert(header.fVersion == SLIM_APPLOG_VERSION);
		assert(header.fNextSeqNum == ++next_seq_num);
		log_size += SLIM_ROUNDUP_P2(SLIM_APPLOG_RECORD_HEADER_SIZE + 25, SLIM_APPLOG_AES_SIZE);
		assert(header.fWriteOffset == SLIM_APPLOG_BLOCK_HEADER_SIZE + log_size);
		assert(header.fAvailSize == self->fBlockSize - SLIM_APPLOG_BLOCK_HEADER_SIZE - log_size);
		read_item_from_buffer(entry->fBlockBuf, next_seq_num - 1 ,&item2, slim_true, slim_nil);
		ok = TAppLogQueueItem_IsSameX(&item, &item2, slim_false);
		assert(ok != slim_false);
		TAppLogQueue_TidyItem(&self->fQueue, &item);
		TAppLogQueue_TidyItem(&self->fQueue, &item2);
	}

	/*finalize*/
	TAppLogManager_LogEntryUnlock(self, pix);
}

static void
test_applog_static_function2(TAppLogManager *self)
{
	TAppLogBuffer buf;
	TAppLogBlockHeader header;

	buf = AppLogBuffer_New0(self->fBlockSize);
	assert(buf != slim_nil);
	TAppLogManager_BlockBufferTidy(self, buf);

	/*check block header immediate after tidy*/
	TAppLogManager_ReadBlockHeader(self, buf, &header);
	assert(header.fMagicNumber == SLIM_APPLOG_MAGIC_NUMBER);
	assert(header.fVersion == SLIM_APPLOG_VERSION);
	assert(header.fNextSeqNum == 0);
	assert(header.fWriteOffset == SLIM_APPLOG_BLOCK_HEADER_SIZE);
	assert(header.fAvailSize == self->fBlockSize - SLIM_APPLOG_BLOCK_HEADER_SIZE);

	/*write some value to header*/
	header.fNextSeqNum = 2147483111;
	header.fWriteOffset = 2147483333;
	header.fAvailSize = 31111;
	slim_memcpy(&header.fDigest, "abcdefghijklmnop", SLIM_CRYPT_MD5_DIGESTSIZE);
	TAppLogManager_WriteBlockHeader(self, buf, &header);
	/*check values written values are correctly*/
	TAppLogManager_ReadBlockHeader(self, buf, &header);
	assert(header.fMagicNumber == SLIM_APPLOG_MAGIC_NUMBER);
	assert(header.fVersion == SLIM_APPLOG_VERSION);
	assert(header.fNextSeqNum == 2147483111);
	assert(header.fWriteOffset == 2147483333);
	assert(header.fAvailSize == 31111);
	assert(0 == slim_memcmp(&header.fDigest, "abcdefghijklmnop", SLIM_CRYPT_MD5_DIGESTSIZE));

	TAppLogBuffer_Delete0(buf);
}

/*
   Check TEST_LOG_ID is registered as entry
*/
static void
test_applog_static_function1(TAppLogManager *self)
{
	slim_pix pix;
	TString ts;

	ts = String_NewCS(TEST_LOG_ID);
	pix = TAppLogManager_FindLogEntryById(self, ts);
	assert(pix != slim_pix_nil);
	TString_Delete(ts);
}

void
test_applog_init(TAppLogManager *self)
{
	slim_bool ok;
	TAppLogManagerInitInfo info;
	slim_int random_seed;

	ok = HTTPStream_Initialize(&gHttpStreamClass);
	assert(ok != slim_false);
	info.fHTTPStreamClass = &gHttpStreamClass;

	random_seed = slimGetTickCountPeer();
	ok = SSL_Initialize(&gSSLClass, random_seed);
	assert(ok != slim_false);
	HTTPStream_RegisterSSLClass(&gHttpStreamClass, &gSSLClass);
	
	info.fWakeupCallback = (AppLogManager_WakeupCallback )Wakeup;

	ok = TAppLogManager_Initialize(self, &info);
	assert(ok != slim_false);

	slimFileDeletePeer(TEST_LOG_FILE);

	/*prepare log entry for widget*/
	TAppLogManager_AddDummyLogEntry(self);

}

void
test_applog_fin(TAppLogManager *self)
{
	TAppLogManager_Finalize(self);
	HTTPStream_Finalize(&gHttpStreamClass);
	SSL_Finalize(&gSSLClass);
	slim_memset(self, 0, sizeof(TAppLogManager));
}

void
test_applog_buffer_static_function(void)
{
	TAppLogManager self;

	/*
	  what is tested.
	  - Check TEST_LOG_ID is registered as entry
	  Tested function
	  - TAppLogManager_FindLogEntryById
	 */
	test_applog_init(&self);
	test_applog_static_function1(&self);
	test_applog_fin(&self);

	/*
	  what is tested.
	  -Write some value to block header. Then read these values and compare
	  read value and write value is same or not
	  Tested function
	  -TAppLogManager_BlockBufferTidy
	  -TAppLogManager_ReadBlockHeader
	  -TAppLogManager_WriteBlockHeader
	  -
	 */
	test_applog_init(&self);
	test_applog_static_function2(&self);
	test_applog_fin(&self);

	/*
	  what is tested.
	  -Write one Log into block buffer by TAppLogManager_WriteLogToBlockBuffer
	  -Write block buffer into file
	  -Compare written data and memory data
	  Tested function
	  -TAppLogManager_WriteLogToBlockBuffer
	  -TAppLogManager_WriteBlockBuffer
	  -TAppLogManager_ReadBlockBuffer
	 */
	test_applog_init(&self);
	test_applog_static_function3(&self, 0/*write log directly*/);
	test_applog_fin(&self);

	/*
	  what is tested.
	  -Write one Log into block buffer by TAppLogManager_PutLog
	  -Write block buffer into file
	  -Compare written data and memory data
	  Tested function
	  -TAppLogManager_WriteLogToBlockBuffer
	  -TAppLogManager_WriteBlockBuffer
	  -TAppLogManager_ReadBlockBuffer
	 */
	test_applog_init(&self);
	test_applog_static_function3(&self, 1/*write log by queue*/);
	test_applog_fin(&self);

	/*
	  Call TAppLogManager_WriteBlockBuffer many times.
	  Tested function
	  -TAppLogManager_ReadBlockBuffer
	  -TAppLogManager_WriteBlockBuffer
	 */
	test_applog_init(&self);
	test_applog_static_function4(&self);
	test_applog_fin(&self);
}
#endif /* SLIM_APPLOG_USE_UNITTEST */
#else
typedef slim_int slim_avoid_compile_error;
#endif /* NF_APPLOG_BUFFER_TEST */
