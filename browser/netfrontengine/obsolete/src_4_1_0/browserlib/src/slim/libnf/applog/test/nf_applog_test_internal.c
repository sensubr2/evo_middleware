/*
	nf_applog_test_internal.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifdef SLIM_CONFIG_USE_APPLOG
#include <slim/private/nf/applog/nf_applog.h>
#include <slim/private/nf/applog/nf_applog_test.h>

#ifdef NF_APPLOG_TEST_INTERNAL

void
TAppLogManager_CheckResponse_Export(TAppLogManager *self)
{
	TAppLogManager_CheckResponse(self);
}

static void
test_applog_static_function1(TAppLogManager *self)
{
	slim_int ret;

	ret = TAppLogManager_Progress(self);
	assert(ret == SLIM_INT_MAX);
}

static void
test_applog_static_function2(TAppLogManager *self)
{
	slim_int ret;
	TAppLogQueueItem item;

	test_applog_queue_make_one_itemX(&item, 10, 25);/*make item*/
	ret = TAppLogManager_PutLog(self, TString_Lock(item.fId), slim_handle_lock(item.fValue), item.fValueLen);
	assert(ret == SLIM_E_OK);
	TString_Unlock(item.fId);
	slim_handle_unlock(item.fValue);
	TAppLogQueue_TidyItem(&self->fQueue, &item);/*delete item*/

	/*
	  one item moved from queue to buffer
	 */
	ret = TAppLogManager_Progress(self);
	assert(ret == SLIM_INT_MAX);
}

static void
notify_info_callback(slim_opaque in_aux, TAppLogNotifyInfo *in_info)
{
	slim_int *expected_value = (slim_int *)in_aux;

	assert(in_info->fType == *expected_value);
	*expected_value = -1000;/*remember it is called*/
}

static void
test_applog_static_function3(TAppLogManager *self)
{
	slim_int ret, expected_value;

	ret = TAppLogManager_Progress(self);
	assert(ret == SLIM_INT_MAX);/*no log to process*/

	TAppLogManager_SetNotifyInfoCallback(self, notify_info_callback, (slim_opaque)&expected_value);

	TAppLogManager_RequestUpdate(self, SLIM_APPLOG_REQUEST_UPDATE_BY_APP);

	expected_value = SLIM_APPLOG_MNGR_QUERY_UPDATE_START;
	ret = TAppLogManager_Progress(self);/*notify_info_callback is called in this*/
	assert(expected_value == -1000);/*callback must be called*/
	assert(ret == 0);
	ret = TAppLogManager_Progress(self);
	assert(ret == SLIM_INT_MAX);/*waiting reply*/

	TAppLogManager_ReplyToQueryUpdate(self, slim_false);/*cancel it*/

	expected_value = SLIM_APPLOG_MNGR_NOTIFY_UPDATE_END;
	ret = TAppLogManager_Progress(self);
	assert(expected_value == -1000);/*callback must be called*/

	ret = TAppLogManager_Progress(self);
	assert(ret == SLIM_INT_MAX);/*no log to process*/
}

static void
test_applog_static_function4(TAppLogManager *self)
{
	slim_int ret, expected_value;

	TAppLogManager_SetNotifyInfoCallback(self, notify_info_callback, (slim_opaque)&expected_value);

	ret = TAppLogManager_Progress(self);
	assert(ret == SLIM_INT_MAX);/*no log to process*/

	TAppLogManager_RequestUpdate(self, SLIM_APPLOG_REQUEST_UPDATE_BY_APP);

	expected_value = SLIM_APPLOG_MNGR_QUERY_UPDATE_START;
	ret = TAppLogManager_Progress(self);/*notify_info_callback3 is called in this*/
	assert(expected_value == -1000);/*callback must be called*/
	assert(ret == 0);/*waiting reply*/
	ret = TAppLogManager_Progress(self);
	assert(ret == SLIM_INT_MAX);/*waiting reply*/

	TAppLogManager_ReplyToQueryUpdate(self, slim_true);/*continue to update*/

	expected_value = SLIM_APPLOG_MNGR_NOTIFY_UPDATE_END;
	for (;;) {
		ret = TAppLogManager_Progress(self);
		assert(ret == 0);
		if (self->fState == SLIM_APPLOG_MNGR_STATE_LOG_WRITING) {
			assert(expected_value == -1000);/*callback must be called*/
			break;
		}
	}

	ret = TAppLogManager_Progress(self);
	assert(ret == SLIM_INT_MAX);/*no log to process*/
}

static void
test_applog_static_function5(TAppLogManager *self)
{
	slim_int ret, expected_value;

	TAppLogManager_SetNotifyInfoCallback(self, notify_info_callback, (slim_opaque)&expected_value);

	ret = TAppLogManager_Progress(self);
	assert(ret == SLIM_INT_MAX);/*no log to process*/

	TAppLogManager_RequestUpdate(self, SLIM_APPLOG_REQUEST_UPDATE_BY_APP);
	TAppLogManager_Abort(self);

	expected_value = 1000;
	ret = TAppLogManager_Progress(self);
	assert(expected_value == 1000);/*callback must not called*/
	assert(self->fState == SLIM_APPLOG_MNGR_STATE_LOG_WRITING);/*request update must be cancel by abort*/
}

static void
test_applog_static_function6(TAppLogManager *self)
{
	slim_int ret, expected_value;

	TAppLogManager_SetNotifyInfoCallback(self, notify_info_callback, (slim_opaque)&expected_value);

	ret = TAppLogManager_Progress(self);
	assert(ret == SLIM_INT_MAX);/*no log to process*/

	TAppLogManager_RequestUpdate(self, SLIM_APPLOG_REQUEST_UPDATE_BY_APP);
	expected_value = SLIM_APPLOG_MNGR_QUERY_UPDATE_START;
	ret = TAppLogManager_Progress(self);
	assert(expected_value == -1000);/*callback is called*/
	assert(self->fState == SLIM_APPLOG_MNGR_STATE_REPLY_WAITING);

	TAppLogManager_Abort(self);
	assert(self->fState == SLIM_APPLOG_MNGR_STATE_REPLY_WAITING);

	expected_value = SLIM_APPLOG_MNGR_NOTIFY_UPDATE_ABORTED;
	ret = TAppLogManager_Progress(self);
	assert(expected_value == -1000);/*callback is called*/
	assert(self->fState == SLIM_APPLOG_MNGR_STATE_LOG_WRITING);/*request update must be cancel by abort*/
}

static void
test_applog_static_function7(TAppLogManager *self, slim_int in_break_state)
{
	slim_int ret, expected_value;

	TAppLogManager_SetNotifyInfoCallback(self, notify_info_callback, (slim_opaque)&expected_value);

	ret = TAppLogManager_Progress(self);
	assert(ret == SLIM_INT_MAX);/*no log to process*/

	TAppLogManager_RequestUpdate(self, SLIM_APPLOG_REQUEST_UPDATE_BY_APP);

	expected_value = SLIM_APPLOG_MNGR_QUERY_UPDATE_START;
	ret = TAppLogManager_Progress(self);/*notify_info_callback3 is called in this*/
	assert(expected_value == -1000);/*callback must be called*/
	assert(ret == 0);/*waiting reply*/
	ret = TAppLogManager_Progress(self);
	assert(ret == SLIM_INT_MAX);/*waiting reply*/

	TAppLogManager_ReplyToQueryUpdate(self, slim_true);/*continue to update*/
	TAppLogManager_Progress(self);

	for (;;) {
		ret = TAppLogManager_Progress(self);
		if (self->fState == in_break_state) {
			TAppLogManager_Abort(self);
			break;
		}
	}

	expected_value = SLIM_APPLOG_MNGR_NOTIFY_UPDATE_ABORTED;
	TAppLogManager_Progress(self);
	assert(expected_value == -1000);/*callback is called*/
	
}

static void
notify_info_callback8(slim_opaque in_aux, TAppLogNotifyInfo *in_info)
{
	slim_int *expected_value = (slim_int *)in_aux;

	assert(in_info->fType == *expected_value);
	*expected_value = -1000;/*remember it is called*/
	TAppLogManager_Abort(in_info->fAppLogManager);
}

static void
test_applog_static_function8(TAppLogManager *self)
{
	slim_int ret, expected_value;

	TAppLogManager_SetNotifyInfoCallback(self, notify_info_callback8, (slim_opaque)&expected_value);

	ret = TAppLogManager_Progress(self);
	assert(ret == SLIM_INT_MAX);/*no log to process*/

	TAppLogManager_RequestUpdate(self, SLIM_APPLOG_REQUEST_UPDATE_BY_APP);

	expected_value = SLIM_APPLOG_MNGR_QUERY_UPDATE_START;
	ret = TAppLogManager_Progress(self);/*notify_info_callback3 is called in this*/
	assert(expected_value == -1000);/*callback must be called*/

	expected_value = SLIM_APPLOG_MNGR_NOTIFY_UPDATE_ABORTED;
	ret = TAppLogManager_Progress(self);/*notify_info_callback3 is called in this*/
	assert(expected_value == -1000);/*callback must be called*/
}

static void
notify_info_callback9(slim_opaque in_aux, TAppLogNotifyInfo *in_info)
{
	slim_int *expected_value = (slim_int *)in_aux;

	assert(in_info->fType == *expected_value);
	if (*expected_value == SLIM_APPLOG_MNGR_QUERY_UPDATE_START) {
		TAppLogManager_ReplyToQueryUpdate(in_info->fAppLogManager, slim_false);
	}
	*expected_value = -1000;
}

static void
test_applog_static_function9(TAppLogManager *self)
{
	slim_int ret, expected_value;

	TAppLogManager_SetNotifyInfoCallback(self, notify_info_callback9, (slim_opaque)&expected_value);

	ret = TAppLogManager_Progress(self);
	assert(ret == SLIM_INT_MAX);/*no log to process*/

	TAppLogManager_RequestUpdate(self, SLIM_APPLOG_REQUEST_UPDATE_BY_APP);

	expected_value = SLIM_APPLOG_MNGR_QUERY_UPDATE_START;
	ret = TAppLogManager_Progress(self);
	assert(expected_value == -1000);/*callback must be called*/

	expected_value = SLIM_APPLOG_MNGR_NOTIFY_UPDATE_END;
	ret = TAppLogManager_Progress(self);
	assert(expected_value == -1000);/*callback must be called*/

	ret = TAppLogManager_Progress(self);
}

static void
notify_info_callback10(slim_opaque in_aux, TAppLogNotifyInfo *in_info)
{
	slim_int *expected_value = (slim_int *)in_aux;

	assert(in_info->fType == *expected_value);
	if (*expected_value == SLIM_APPLOG_MNGR_QUERY_UPDATE_START) {
		TAppLogManager_ReplyToQueryUpdate(in_info->fAppLogManager, slim_true);
	}
	*expected_value = -1000;
}

static slim_int gExpectedValue10;
static void
test_applog_static_function10(TAppLogManager *self)
{
	slim_int ret;

	TAppLogManager_SetNotifyInfoCallback(self, notify_info_callback10, (slim_opaque)&gExpectedValue10);

	ret = TAppLogManager_Progress(self);
	assert(ret == SLIM_INT_MAX);/*no log to process*/

	TAppLogManager_RequestUpdate(self, SLIM_APPLOG_REQUEST_UPDATE_BY_APP);

	gExpectedValue10 = SLIM_APPLOG_MNGR_QUERY_UPDATE_START;
	ret = TAppLogManager_Progress(self);
	assert(gExpectedValue10 == -1000);/*callback must be called*/

	ret = TAppLogManager_Progress(self);
	ret = TAppLogManager_Progress(self);
	/*callback is called in finalize(). Because finalize() calls abort()*/
	gExpectedValue10 = SLIM_APPLOG_MNGR_NOTIFY_UPDATE_ABORTED;
}

static void
notify_info_callback11(slim_opaque in_aux, TAppLogNotifyInfo *in_info)
{
	slim_int *expected_value = (slim_int *)in_aux;
	TAppLogManager *self = in_info->fAppLogManager;

	assert(in_info->fType == *expected_value);
	TAppLogManager_AddPreferenceXML(self, SLIM_T("abc"), 3);
	TAppLogManager_Progress(self);
	TAppLogManager_PutLog(self, SLIM_T("hoge"), SLIM_T("val"), 3);
	TAppLogManager_RequestUpdate(self, 2);
	{
		TAppLogManagerPrefSet set;
		TAppLogManager_SetPref(self, &set);
	}
	{
		TAppLogManager_SetAuthInfo(self, SLIM_T(""), SLIM_T(""), SLIM_T(""));
	}
	TAppLogManager_ReplyToQueryUpdate(self, slim_true);
	*expected_value = -1000;
}

static slim_int gExpectedValue11;

static void
test_applog_static_function11(TAppLogManager *self)
{
	slim_int ret;

	TAppLogManager_SetNotifyInfoCallback(self, notify_info_callback11, (slim_opaque)&gExpectedValue11);

	ret = TAppLogManager_Progress(self);
	assert(ret == SLIM_INT_MAX);/*no log to process*/

	TAppLogManager_RequestUpdate(self, SLIM_APPLOG_REQUEST_UPDATE_BY_APP);

	gExpectedValue11 = SLIM_APPLOG_MNGR_QUERY_UPDATE_START;
	ret = TAppLogManager_Progress(self);
	assert(gExpectedValue11 == -1000);/*callback must be called*/

	ret = TAppLogManager_Progress(self);
	ret = TAppLogManager_Progress(self);

		/*callback is called in finalize(). Because finalize() calls abort()*/
	gExpectedValue11 = SLIM_APPLOG_MNGR_NOTIFY_UPDATE_ABORTED;

}

void
test_applog_http_init(TAppLogManager *self)
{
	slim_int ret;

	ret = TAppLogManager_SetAuthInfo(self, SLIM_T("uid"), SLIM_T("pas"), SLIM_T(HTTP_TEST_POST_URL));
	assert(ret == SLIM_E_OK);
}

void
test_applog_static_function(void)
{
	TAppLogManager self;

	/*what is tested.
	  - Call progress() while there is no queue item.
	 */
	test_applog_init(&self);
	test_applog_http_init(&self);
	test_applog_static_function1(&self);
	test_applog_fin(&self);

	/*what is tested.
	  - Add one log and call progress once.
	 */
	test_applog_init(&self);
	test_applog_http_init(&self);
	test_applog_static_function2(&self);
	test_applog_fin(&self);

	/*what is tested
	- Request update and cancel it
	- Check callback sequence and expected callback value
	 */
	test_applog_init(&self);
	test_applog_http_init(&self);
	test_applog_static_function3(&self);
	test_applog_fin(&self);

	/*what is tested
	- Post data
	- chunked POST
	 */
	test_applog_init(&self);
	test_applog_http_init(&self);
	test_applog_static_function4(&self);
	test_applog_fin(&self);

	/*what is tested
	  -Call RequestUpdate
	  -Abort immediate after calling RequestUpdate
	 */
	test_applog_init(&self);
	test_applog_http_init(&self);
	test_applog_static_function5(&self);
	test_applog_fin(&self);

	/*what is tested
	  -Call RequestUpdate
	  -Call Progress once
	  -Abort
	 */
	test_applog_init(&self);
	test_applog_http_init(&self);
	test_applog_static_function6(&self);
	test_applog_fin(&self);

	/*what is tested
	  -Call RequestUpdate
	  -Reply true
	  -Call Progress some time
	  -Abort
	 */
	test_applog_init(&self);
	test_applog_http_init(&self);
	test_applog_static_function7(&self, SLIM_APPLOG_MNGR_STATE_PREPARE_SENDING);
	test_applog_fin(&self);

	test_applog_init(&self);
	test_applog_http_init(&self);
	test_applog_static_function7(&self, SLIM_APPLOG_MNGR_STATE_DATA_SENDING);
	test_applog_fin(&self);

	test_applog_init(&self);
	test_applog_http_init(&self);
	test_applog_static_function7(&self, SLIM_APPLOG_MNGR_STATE_RSP_RECEIVING);
	test_applog_fin(&self);

	test_applog_init(&self);
	test_applog_http_init(&self);
	test_applog_static_function7(&self, SLIM_APPLOG_MNGR_STATE_RSP_RECIEVED);
	test_applog_fin(&self);

	/*
	  what is tested
	  - Abort in query callback
	 */
	test_applog_init(&self);
	test_applog_http_init(&self);
	test_applog_static_function8(&self);
	test_applog_fin(&self);

	/*
	  what is tested
	  - ReplyUpdate(false) in query callback
	 */
	test_applog_init(&self);
	test_applog_http_init(&self);
	test_applog_static_function9(&self);
	test_applog_fin(&self);

	/*
	  what is tested
	  - ReplyUpdate(true) in query callback
	 */
	test_applog_init(&self);
	test_applog_http_init(&self);
	test_applog_static_function10(&self);
	test_applog_fin(&self);

	/*
	  what is tested(Endurance test)
	  - Call some APIs in callback
	 */
	test_applog_init(&self);
	test_applog_http_init(&self);
	test_applog_static_function11(&self);
	test_applog_fin(&self);
	
}

#else
typedef int avoid_compile_error;

#endif /* NF_APPLOG_TEST_INTERNAL */

#else
typedef int avoid_compile_error2;

#endif /* SLIM_CONFIG_USE_APPLOG */
