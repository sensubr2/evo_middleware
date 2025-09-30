/*
	nf_applog_test_util.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef NF_APPLOG_TEST_UTIL_H_PRIVATE
#define NF_APPLOG_TEST_UTIL_H_PRIVATE

#include <slim/private/nf/applog/nf_applog.h>
#include <assert.h>

SLIM_BEGIN_C_LINKAGE

void test_applog_init(TAppLogManager *self);
void test_applog_fin(TAppLogManager *self);
TString AppLogManager_MakeFileName(TString in_id);
void test_applog_queue(void);
extern void test_applog_buffer_static_function(void);
extern void test_applog_http_static_function(void);
void test_chunk_post(void);
slim_char* get_random_char(void);
slim_int TAppLogManager_WriteBlockBuffer_Export(TAppLogManager *self, TAppLogEntry *in_entry);
void test_applog_http_init(TAppLogManager *self);
void test_applog_static_function(void);
void test_applog_queue_make_one_itemX(TAppLogQueueItem *self, slim_int in_max_id_len, slim_int in_max_value_len);
void TAppLogManager_CheckResponse_Export(TAppLogManager *self);
void set_random_peer_failure(slim_bool in_enable);
void set_random_alloc_failure(slim_bool in_enable);
slim_bool hit_test(slim_int in_ratio);
slim_bool does_set_random_alloc_failure(void);
slim_bool read_item_from_buffer(TAppLogBuffer in_buf, slim_int in_target,TAppLogQueueItem *out_item, slim_bool in_decrypt, slim_int *out_seq);
void TAppLogManager_AddDummyLogEntry(TAppLogManager *self);
void test_applog_xml_static_function(void);


#define HTTP_TEST_POST_URL "http://157.78.56.128/contents/latest/nf4/Widget/contents/ChunkPost/chunk_result.php"
#define TEST_LOG_ID    SLIM_T("widget")
#define TEST_LOG_FILE SLIM_T("widget.dat")
#define POSTED_FILE SLIM_T("\\\\adam\\adam\\contents\\latest\\nf4\\Widget\\contents\\ChunkPost\\uploadedfile")
#define INFLATE_EXE SLIM_T("\\\\adam\\adam\\contents\\latest\\nf4\\Widget\\contents\\ChunkPost\\inflate.exe \\\\adam\\adam\\contents\\latest\\nf4\\Widget\\contents\\ChunkPost\\uploadedfile \\\\adam\\adam\\contents\\latest\\nf4\\Widget\\contents\\ChunkPost\\uploadedfile_inflated")
#define INFLATED_FILE SLIM_T("\\\\adam\\adam\\contents\\latest\\nf4\\Widget\\contents\\ChunkPost\\uploadedfile_inflated")

#define C_POSTED_FILE _T("\\\\adam\\adam\\contents\\latest\\nf4\\Widget\\contents\\ChunkPost\\uploadedfile")
#define C_INFLATE_EXE _T("\\\\adam\\adam\\contents\\latest\\nf4\\Widget\\contents\\ChunkPost\\inflate.exe \\\\adam\\adam\\contents\\latest\\nf4\\Widget\\contents\\ChunkPost\\uploadedfile \\\\adam\\adam\\contents\\latest\\nf4\\Widget\\contents\\ChunkPost\\uploadedfile_inflated")
#define C_INFLATED_FILE _T("\\\\adam\\adam\\contents\\latest\\nf4\\Widget\\contents\\ChunkPost\\uploadedfile_inflated")


#define POST_FILE SLIM_T("c:\\post_test_data")

SLIM_END_C_LINKAGE

#endif /*NF_APPLOG_TEST_UTIL_H_PRIVATE*/
