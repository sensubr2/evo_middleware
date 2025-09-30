/*
	nf_applog_queue_test.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_APPLOG
#include <slim/private/nf/applog/nf_applog.h>
#include <slim/nf/applog/nf_applog.h>
#include <slim/private/nf/applog/nf_applog_test.h>

#ifdef SLIM_APPLOG_USE_UNITTEST

#define TEST_ITEM_NUM 100
struct TAppLogQueueTest_ {
	TAppLogQueueItem fItem[TEST_ITEM_NUM];
	slim_int fIndex;
	slim_int fHead;
};
typedef struct TAppLogQueueTest_ TAppLogQueueTest;

static void
TAppLogQueueTest_Initialize(TAppLogQueueTest *self)
{
	slim_memset(self, 0, sizeof(TAppLogQueueTest));
}

static void
TAppLogQueueTest_Finalize(TAppLogQueueTest *self)
{
}

slim_bool
TAppLogQueueItem_IsSameX(TAppLogQueueItem *dest, TAppLogQueueItem *src, slim_bool in_cmp_time)
{
	slim_int ret;
	void *s, *d;
	
	if (!TString_EqualTS(dest->fId, src->fId)) {
		return slim_false;
	}
	if (in_cmp_time) {
		if (dest->fTime.day != src->fTime.day) {
			return slim_false;
		}
		if (dest->fTime.msec != src->fTime.msec) {
			return slim_false;
		}
	}
	if (dest->fValueLen != src->fValueLen) {
		return slim_false;
	}
	s = slim_handle_locate(src->fValue);
	d = slim_handle_locate(dest->fValue);
	ret = slim_memcmp(s, d, src->fValueLen);
	slim_handle_unlocate(dest->fValue);
	slim_handle_unlocate(src->fValue);

	if (ret != 0) {
		return slim_false;
	}
	return slim_true;
}

slim_bool
TAppLogQueueItem_IsSame(TAppLogQueueItem *dest, TAppLogQueueItem *src)
{
	return TAppLogQueueItem_IsSameX(dest, src, slim_true);
}

/**
 * copy item
 */
static slim_bool
TAppLogQueueItem_Copy(TAppLogQueueItem *dest, TAppLogQueueItem *src)
{
	void *d, *s;
	
	dest->fId = String_NewTS(src->fId);
	if (dest->fId == slim_nil) {
		return slim_false;
	}
	dest->fTime = src->fTime;
	dest->fValue = slim_handle_alloc(src->fValueLen);
	if (dest->fValue == slim_nil) {
		TString_Delete(dest->fId);
		return slim_false;
	}
	
	d = slim_handle_locate(dest->fValue);
	s = slim_handle_locate(src->fValue);
	slim_memcpy(d, s, src->fValueLen);
	slim_handle_unlocate(src->fValue);
	slim_handle_unlocate(dest->fValue);

	dest->fValueLen = src->fValueLen;
	return slim_true;
}

#define TEST_ID_MAX_LEN 80
#define TEST_VALUE_MAX_LEN 100

#define test_applog_queue_make_one_item(self) \
	test_applog_queue_make_one_itemX(self, TEST_ID_MAX_LEN, TEST_VALUE_MAX_LEN)

void
test_applog_queue_make_one_itemX(TAppLogQueueItem *self, slim_int in_max_id_len, slim_int in_max_value_len)
{
	slim_bool ok;
	slim_int i, id_len, value_len;
	TStringFormatCookie cookie;
	slim_char *p;
	
	id_len = in_max_id_len;
	self->fId = String_NewCS(SLIM_T(""));
	assert(self->fId != slim_nil);
	TString_StartFormat(self->fId, &cookie);
	ok = TString_FormatReserve(self->fId, &cookie, id_len);
	for (i = 0; i < id_len; i++) {
		TString_FormatSS(self->fId, &cookie, get_random_char(), 1);
	}
	TString_EndFormat(self->fId, &cookie);
	
	ok = slim_time_currenttime(&self->fTime);
	assert(ok != slim_false);

	value_len = in_max_value_len;
	self->fValue = slim_handle_alloc(value_len);
	assert(self->fValue != slim_nil);
	p = slim_handle_locate(self->fValue);
	for (i = 0; i < value_len; i++) {
		*(p + i) = *get_random_char();
	}
	slim_handle_unlocate(self->fValue);
	self->fValueLen = value_len;
}

static void
test_applog_queue_util_post_one_item(TAppLogQueue *self, TAppLogQueueTest *in_test)
{
	slim_bool ok;
	TAppLogQueueItem item;

	if (in_test) {
		assert(in_test->fIndex < TEST_ITEM_NUM);
	}
	test_applog_queue_make_one_item(&item);
	ok = TAppLogQueue_PostItem(self, &item);
	assert(ok != slim_false);
	if (in_test) {
		TAppLogQueueItem_Copy(&in_test->fItem[in_test->fIndex++], &item);
	}
}

static void
test_applog_queue_util_get_one_item(TAppLogQueue *self, TAppLogQueueTest *in_test)
{
	slim_bool ok;
	TAppLogQueueItem item;

	ok = TAppLogQueue_GetItem(self, &item);
	assert(ok != slim_false);

	if (in_test) {
		assert(in_test->fIndex > 0);
		ok = TAppLogQueueItem_IsSame(&item, &in_test->fItem[in_test->fHead]);
		assert(ok != slim_false);
		TAppLogQueue_TidyItem(self, &in_test->fItem[in_test->fHead]);
		in_test->fHead++;
	}

	TAppLogQueue_TidyItem(self, &item);
}

/**
 * test post and get
 */
void
test_applog_queue_4(void)
{
	slim_bool ok;
	TAppLogQueue self;
	TAppLogQueueTest qtest;
	slim_int i;

	ok = TAppLogQueue_Initialize(&self);
	assert(ok != slim_false);
	TAppLogQueueTest_Initialize(&qtest);

	for (i = 0; i < TEST_ITEM_NUM; i++) {
		test_applog_queue_util_post_one_item(&self, &qtest);
	}
	for (i = 0; i < TEST_ITEM_NUM; i++) {
		test_applog_queue_util_get_one_item(&self, &qtest);
	}
	
	TAppLogQueueTest_Finalize(&qtest);
	TAppLogQueue_Finalize(&self);
}

/**
 * test TAppLogQueue_CheckAvailSize
 */
void
test_applog_queue_3(void)
{
	slim_bool ok;
	TAppLogQueue self;
	TAppLogQueueItem item;

	ok = TAppLogQueue_Initialize(&self);
	assert(ok != slim_false);

	/*first, no quota*/
	ok = TAppLogQueue_CheckAvailSize(&self, SLIM_T(""), SLIM_INT_MAX);
	assert(ok != slim_false);
	/*set quota*/
	ok = TAppLogQueue_SetQuota(&self, 100);
	assert(ok != slim_false);

	/*check avai size*/
	ok = TAppLogQueue_CheckAvailSize(&self, SLIM_T(""), 99 - self.fItemSize);
	assert(ok != slim_false);
	ok = TAppLogQueue_CheckAvailSize(&self, SLIM_T(""), 100 - self.fItemSize);
	assert(ok != slim_false);
	ok = TAppLogQueue_CheckAvailSize(&self, SLIM_T(""), 101 - self.fItemSize);
	assert(ok == slim_false);

	/*quota unlimited*/
	ok = TAppLogQueue_SetQuota(&self, -1);
	assert(ok != slim_false);
#if 0
	/*post one item and set quota should fail*/
	test_applog_queue_util_post_one_item(&self, slim_nil);
	ok = TAppLogQueue_SetQuota(&self, 100 - self.fItemSize);
	assert(ok == slim_false);


	/*get one item and set quota should success*/
	test_applog_queue_util_get_one_item(&self, slim_nil);
#endif
	ok = TAppLogQueue_SetQuota(&self, 100 - self.fItemSize);
	assert(ok != slim_false);

	/*post two item. Posting second item should fail because the queue has quota limit.*/
	test_applog_queue_make_one_itemX(&item, 30, 30);
	ok = TAppLogQueue_PostItem(&self, &item);
	assert(ok != slim_false);
	test_applog_queue_make_one_itemX(&item, 30, 30);
	ok = TAppLogQueue_PostItem(&self, &item);
	assert(ok == slim_false);
	TAppLogQueue_TidyItem(&self, &item);
	/**/
	ok = TAppLogQueue_GetItem(&self, &item);
	assert(ok != slim_false);
	TAppLogQueue_TidyItem(&self, &item);
	
	TAppLogQueue_Finalize(&self);
}

/**
 * remand test
 */
void
test_applog_queue_2(void)
{
	slim_bool ok;
	TAppLogQueue self;
	TAppLogQueueItem item1, item2, item3, item;

	ok = TAppLogQueue_Initialize(&self);
	assert(ok != slim_false);

	test_applog_queue_make_one_item(&item1);
	test_applog_queue_make_one_item(&item2);
	test_applog_queue_make_one_item(&item3);

	/*post item1*/
	ok = TAppLogQueue_PostItem(&self, &item1);
	assert(ok != slim_false);
	/*peek test*/
	ok = TAppLogQueue_PeekItem(&self, &item);
	assert(ok != slim_false);
	ok = TAppLogQueueItem_IsSame(&item1, &item);
	assert(ok != slim_false);
	/*post item2*/
	ok = TAppLogQueue_PostItem(&self, &item2);
	assert(ok != slim_false);
	/*peek test. The head must be item1*/
	ok = TAppLogQueue_PeekItem(&self, &item);
	assert(ok != slim_false);
	ok = TAppLogQueueItem_IsSame(&item1, &item);
	assert(ok != slim_false);
	/*Remand item3 */
	ok = TAppLogQueue_RemandItem(&self, &item3);
	assert(ok != slim_false);
	/*peek test. The head must be item3*/
	ok = TAppLogQueue_PeekItem(&self, &item);
	assert(ok != slim_false);
	ok = TAppLogQueueItem_IsSame(&item3, &item);
	assert(ok != slim_false);

	/*order should be 3->1->2*/
	ok = TAppLogQueue_GetItem(&self, &item);
	assert(ok != slim_false);
	ok = TAppLogQueueItem_IsSame(&item3, &item);
	assert(ok != slim_false);
	TAppLogQueue_TidyItem(&self, &item);

	ok = TAppLogQueue_GetItem(&self, &item);
	assert(ok != slim_false);
	ok = TAppLogQueueItem_IsSame(&item1, &item);
	assert(ok != slim_false);
	TAppLogQueue_TidyItem(&self, &item);

	ok = TAppLogQueue_GetItem(&self, &item);
	assert(ok != slim_false);
	ok = TAppLogQueueItem_IsSame(&item2, &item);
	assert(ok != slim_false);
	TAppLogQueue_TidyItem(&self, &item);

	TAppLogQueue_Finalize(&self);
}

/**
 * simple initialize/finalize
 */
void
test_applog_queue_1(void)
{
	slim_bool ok;
	TAppLogQueue self;
	TAppLogQueueItem item;

	ok = TAppLogQueue_Initialize(&self);
	assert(ok != slim_false);

	ok = TAppLogQueue_GetItem(&self, &item);
	assert(ok == slim_false);
	ok = TAppLogQueue_PeekItem(&self, &item);
	assert(ok == slim_false);
	
	TAppLogQueue_Finalize(&self);
}

void
test_applog_queue(void)
{
	/*simple initialize/finalize*/
	test_applog_queue_1();
	/*remand and peek test*/
	test_applog_queue_2();
	/*test check avail size*/
	test_applog_queue_3();
	/*post and get*/
	test_applog_queue_4();
}

#else
typedef int avoid_compile_error;

#endif /* SLIM_APPLOG_USE_UNITTEST */

#else
typedef int avoid_compile_error2;

#endif /* SLIM_CONFIG_USE_APPLOG */
