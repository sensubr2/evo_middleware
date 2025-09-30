/*
	polling_client.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <slim/slim.h>

#include <slim/app/pollingc.h>
#include <slim/app/ce_apppeer.h>

#include "ebl.h"
#include "eblprivate.h"
#include "StdBrowser/windw3pn.h"
/* type */
#define SLIM_3PN_POLLING_BUFSIZE (4 * 1024)
#define SLIM_3PN_POLLING_MIN_SLEEP 10

/* macro */
#define PollingClient_New0() ((TPollingClient)slim_handle_alloc(sizeof(iTPollingClient)))
#define TPollingClient_Delete0(self) (slim_handle_free((slim_handle)(self)))
#define TPollingClient_Lock(self) ((iTPollingClient *)slim_handle_lock((slim_handle)(self)))
#define TPollingClient_Unlock(self) (slim_handle_unlock((slim_handle)(self)))
#define TPollingClient_Locate(self) ((iTPollingClient *)slim_handle_locate((slim_handle)(self)))
#define TPollingClient_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))

/* prototype */
static slim_int TPollingClient_OpenState(TPollingClient self, slim_int in_state);
static slim_int TPollingClient_SendState(TPollingClient self, slim_int in_state);
static slim_int TPollingClient_RecvState(TPollingClient self, slim_int in_state);
static slim_int TPollingClient_NullState(TPollingClient self, slim_int in_state);

/* extern */
extern TString TApp3PNPolling_LastNotifyID(slim_opaque self);
extern void TApp3PNPolling_Close_Window(slim_opaque self, TURLString in_url);
extern TAWSWindow TApp3PNPolling_SetLocation(slim_opaque self, TURLString in_url, slim_int in_priority, TString in_notify_id);
extern slim_bool TApp3PNPolling_Add_Window(slim_opaque self, TURLString in_url, slim_int in_priority, TAWSWindow in_wnd, TString in_id);

static slim_int
iTPollingClient_PrepareForNext(iTPollingClient *iself)
{
	SLIM_ASSERT(iself != slim_nil);

	if (iself->fStream != slim_nil) {
		THTTPStream_Delete(iself->fStream);
		iself->fStream = slim_nil;
	}
	iself->fStateProc = TPollingClient_OpenState;
	iself->fTimeout = iself->fPeriod + slimGetTickCount();

	return iself->fPeriod;
}

static slim_int
PollingClient_Priority_SStoi(slim_char *in_s, slim_int in_len)
{
	SLIM_DP(("PollingClient_Priority_SStoi:%.*s", in_len, in_s));

	/* refer to [imgs_12_76_827612.pdf] Section 5.6.1.a about the string */
	if (slim_ss_streq_cs(in_s, in_len, SLIM_T("general")) || slim_ss_streq_cs(in_s, in_len, SLIM_T("/general"))) {
		return SLIM_3PN_PRIORITY_GENERAL;
	} else if (slim_ss_streq_cs(in_s, in_len, SLIM_T("info")) || slim_ss_streq_cs(in_s, in_len, SLIM_T("/info"))) {
		return SLIM_3PN_PRIORITY_INFO;
	} else if (slim_ss_streq_cs(in_s, in_len, SLIM_T("warning")) || slim_ss_streq_cs(in_s, in_len, SLIM_T("/warning"))) {
		return SLIM_3PN_PRIORITY_WARNING;
	} else if (slim_ss_streq_cs(in_s, in_len, SLIM_T("fault")) || slim_ss_streq_cs(in_s, in_len, SLIM_T("/fault"))) {
		return SLIM_3PN_PRIORITY_FAULT;
	} else if (slim_ss_streq_cs(in_s, in_len, SLIM_T("emergency")) || slim_ss_streq_cs(in_s, in_len, SLIM_T("/emergency"))) {
		return SLIM_3PN_PRIORITY_EMERGENCY;
	} else {
		SLIM_ASSERT(slim_false);
		return SLIM_3PN_PRIORITY_NONE;
	}
}

static void
TPollingClient_NotifyLastError(TPollingClient self)
{
	slim_int last_error = TPollingClient_LastErrorCode(self);

	switch (last_error) {
#ifdef SLIM_CONFIG_SUPPORT_FULL_CEA  /*This is not needed for standard HBBTV product so disable to avoid linking errors while building for target*/
#ifdef SLIM_CONFIG_3PN_POLLING_TIMEOUT_RETRY_COUNT
	case SLIM_POLLING_E_TIMEOUT:
		ceaExt3PNPollingNotifyPeer(CEA_3PN_POLLING_STATUS_TIMEOUT);
		break;
#endif
	case SLIM_POLLING_E_NOMEM:
		ceaExt3PNPollingNotifyPeer(CEA_3PN_POLLING_STATUS_NOMEM);
		break;
	case SLIM_POLLING_E_CANCEL:
		ceaExt3PNPollingNotifyPeer(CEA_3PN_POLLING_STATUS_CANCEL);
		break;
	case SLIM_POLLING_E_SAME:
		ceaExt3PNPollingNotifyPeer(CEA_3PN_POLLING_STATUS_SAME);
		break;
#endif /*SLIM_CONFIG_SUPPORT_FULL_CEA*/
	default:
		break;
	}
}

/**
 * Parse reponse message body
 *
 * @param
 *	TPollingClient *self
 *
 * @return
 *	SLIM_POLLING_E_OK		success
 *	SLIM_POLLING_E_NOMEM	no memory
 *	SLIM_POLLING_E_NOTFOUND	can't find message body or format error or failed to setlocation
 *	SLIM_POLLING_E_SAME		notifyID is the same as last display one, current message will be ignored
 *	SLIM_POLLING_E_CANCEL	notifyURL is ended with "?cancel", refered notification window will be closed
 *
 */
static slim_int
TPollingClient_ProcessMessageBody(TPollingClient self)
{
	iTPollingClient *iself;
	TURLString url = slim_nil;
	TString id = slim_nil, lastid;
	slim_int priority, ret;
	TAWSWindow wnd;

	slim_split_ss ss[2];
	slim_bool is_cancel;	

	iself = TPollingClient_Lock(self);
	SLIM_ASSERT(iself);

	SLIM_SPLIT_SS_SET(ss[0], TString_Lock(iself->fReceivedData), TString_Length(iself->fReceivedData));

	/* notifyID */
	if (!slim_splboth_str(ss, SLIM_HTTP_STREAM_TEXT_CRLF)) {
		ret = SLIM_POLLING_E_NOTFOUND;
		goto error_exit;
	}
	slim_ss_zapwhite(&ss[1].s, &ss[1].len);
	id = String_NewSS(ss[1].s, ss[1].len);
	if (id == slim_nil) {
		ret = SLIM_POLLING_E_NOMEM;
		goto error_exit;
	}
	/* event type */
	if (!slim_splboth_str(ss, SLIM_HTTP_STREAM_TEXT_CRLF)) {
		ret = SLIM_POLLING_E_NOTFOUND;
		goto error_exit;
	}
	slim_ss_zapwhite(&ss[1].s, &ss[1].len);
	priority = PollingClient_Priority_SStoi(ss[1].s, ss[1].len);
	/* todo priority check with fType */

	lastid = TApp3PNPolling_LastNotifyID(iself->fEbl);
	if (lastid) {
		if (TString_EqualTS(id, lastid)) {
			ret = SLIM_POLLING_E_SAME;
			goto error_exit;
		}
	}

	/* notifyURL */
	/* if the url is end with "?cancel" cancel the notification window */
	slim_ss_zapwhite(&ss[0].s, &ss[0].len);
	if (slim_ss_streq_cs(ss[0].s + ss[0].len - 7, 7, SLIM_T("?cancel"))) {
		is_cancel = slim_true;
		url = URLString_NewSS(ss[0].s, ss[0].len - 7);
	} else {
		is_cancel = slim_false;
		url = URLString_NewSS(ss[0].s, ss[0].len);
	}
	if (url == slim_nil) {
		ret = SLIM_POLLING_E_NOMEM;
		goto error_exit;
	}

	if (is_cancel) {
		TApp3PNPolling_Close_Window(iself->fEbl, url);
		ret = SLIM_POLLING_E_CANCEL;
		goto error_exit;
	} else {
		wnd = TApp3PNPolling_SetLocation(iself->fEbl, url, priority, id);
		if (wnd) {
			if (!TApp3PNPolling_Add_Window(iself->fEbl, url, priority, wnd, id)) {
				ret = SLIM_POLLING_E_NOMEM;
				goto error_exit;
			}
		} else {
			ret = SLIM_POLLING_E_NOTFOUND;
			goto error_exit;
		}
	}
	TString_Unlock(iself->fReceivedData);
	TPollingClient_Unlock(self);
	return SLIM_POLLING_E_OK;

error_exit:
	if (id) {
		TString_Delete(id);
	}
	if (url) {
		TURLString_Delete(url);
	}
	TString_Unlock(iself->fReceivedData);
	TPollingClient_Unlock(self);
	return ret;
}

static slim_int
TPollingClient_OpenState(TPollingClient self, slim_int in_state)
{
	iTPollingClient *iself;
	slim_int i_ret;
	sEBL		*iselfebl;


	SLIM_DP(("TPollingClient_OpenState in! self = 0x%x", self));

	iself = TPollingClient_Lock(self);
	iselfebl = slim_handle_lock(iself->fEbl);

#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
	SLIM_ASSERT(iself->fStream == slim_nil);
	iself->fStream = HTTPStream_New(&(iselfebl->fChannelClass->fStreamClass));
	if (iself->fStream == slim_nil) {
		iself->fLastErrorCode = SLIM_POLLING_E_NOMEM;
		SLIM_DP(("PollingClient_New():fStream alloc error"));
		goto error_exit;
	}

	/* request */
	i_ret = THTTPStream_CreateRequest(iself->fStream, SLIM_HTTP_METHOD_GET, iself->fPollingURL, iselfebl->fHeader, slim_nil,
										SLIM_HTTP_VERSION_1_1, SLIM_HTTP_CACHECONTROL_NOCACHE, slim_false, iselfebl->fChannelClass->fSSLFlag);

	if (SLIM_E_OK != i_ret) {
		SLIM_DP(("PollingClient_New():THTTPStream_CreateRequest() returned error(%d).", i_ret));
		iself->fLastErrorCode = SLIM_POLLING_E_NOMEM;
		goto error_exit;
	}
	iself->fStateProc = TPollingClient_SendState;
#endif /* SLIM_CONFIG_CEA_2014_A_EXTENSION */

	slim_handle_unlock(iself->fEbl);
	TPollingClient_Unlock(self);
	
	return TPollingClient_SendState(self, 0);

error_exit:
	if (iself->fStream) {
		THTTPStream_Delete(iself->fStream);
		iself->fStream = slim_nil;
	}
	slim_handle_unlock(iself->fEbl);
	TPollingClient_Unlock(self);

	return -1;
}

static slim_int
TPollingClient_SendState(TPollingClient self, slim_int in_state)
{
	iTPollingClient *iself;
	slim_int sleep;
	slim_int result;

	SLIM_DP(("TPollingClient_SendState in! self = 0x%x", self));

	iself = TPollingClient_Lock(self);
	SLIM_ASSERT(iself);

#ifdef SLIM_CONFIG_3PN_POLLING_TIMEOUT_RETRY_COUNT
	if (iself->fRetryCount > SLIM_CONFIG_3PN_POLLING_TIMEOUT_RETRY_LIMIT) {
		iself->fLastErrorCode = SLIM_POLLING_E_TIMEOUT;
		TPollingClient_Unlock(self);
		TPollingClient_NotifyLastError(self);
		return -1;
	}
#endif
	/* send */
	iself->fLastErrorCode = result = THTTPStream_SendRequest(iself->fStream, &sleep);
	sleep = -1;

	switch (result) {
	case SLIM_E_OK:
		iself->fStateProc = TPollingClient_RecvState;
		iself->fReceivedBuffer = slim_memory_alloc(SLIM_3PN_POLLING_BUFSIZE);
		if (iself->fReceivedBuffer == slim_nil) {
			iself->fLastErrorCode = SLIM_POLLING_E_NOMEM;
			SLIM_DP(("TPollingClient_SendState() : fReceivedBuffer alloc no memory."));
		} else {
			sleep = SLIM_3PN_POLLING_MIN_SLEEP;
		}
		break;
	case SLIM_E_WOULDBLOCK:
	case SLIM_E_IOSLEEP:
		sleep = SLIM_3PN_POLLING_MIN_SLEEP;
		break;
	case SLIM_E_NOMEM:
		iself->fLastErrorCode = SLIM_POLLING_E_NOMEM;
		SLIM_DP(("TPollingClient_SendState() : THTTPStream_SendRequest() no memory."));
		break;
#ifdef SLIM_CONFIG_3PN_POLLING_TIMEOUT_RETRY_COUNT
	case SLIM_HTTP_E_DNS_TIMEDOUT:
	case SLIM_HTTP_E_REQTIMEDOUT:
	case SLIM_HTTP_E_RSPTIMEDOUT:
		iself->fRetryCount ++;
		/* fall through */
#endif
	default:
		iTPollingClient_PrepareForNext(iself);
		SLIM_DP(("TPollingClient_SendState() : THTTPStream_SendRequest() returned error(%d).", result));
		break;
	}
	
	TPollingClient_Unlock(self);
	TPollingClient_NotifyLastError(self);

	return sleep;
}

static slim_int
TPollingClient_RecvState(TPollingClient self, slim_int in_state)
{
	iTPollingClient *iself;
	slim_int result;
	slim_int len;
	slim_int sleep;
	slim_bool ok;

	SLIM_DP(("TPollingClient_RecvState in! self = 0x%x", self));

	iself = TPollingClient_Lock(self);
	SLIM_ASSERT(iself);

	/* receive */
	iself->fLastErrorCode = result = THTTPStream_ReceiveResponse(iself->fStream, iself->fReceivedBuffer, SLIM_3PN_POLLING_BUFSIZE, &len, &sleep);
	sleep = -1;

	switch (result) {
	case SLIM_E_OK:
	case SLIM_E_WOULDBLOCK:
	case SLIM_E_IOSLEEP:
		if (len > 0) {
			if (iself->fReceivedData == slim_nil) {
				iself->fReceivedData = String_NewSS((slim_char *)iself->fReceivedBuffer, len);
				if (iself->fReceivedData == slim_nil) {
					iself->fLastErrorCode = SLIM_POLLING_E_NOMEM;
					SLIM_DP(("TPollingClient_RecvState() : fReceivedData alloc no memory."));
					break;
				}
			} else {
				ok = TString_AppendSS(iself->fReceivedData, (slim_char *)iself->fReceivedBuffer, len);
				if (!ok) {
					iself->fLastErrorCode = SLIM_POLLING_E_NOMEM;
					SLIM_DP(("TPollingClient_RecvState() : TString_AppendSS no memory."));
					break;
				}
			}
		}
		if (result == SLIM_E_OK) {
			/* empty body */
			if (iself->fReceivedData == slim_nil || TString_Length(iself->fReceivedData) == 0) {
				sleep = iTPollingClient_PrepareForNext(iself);
			} else {
				iself->fStateProc = TPollingClient_NullState;/* set null progress to prevent a nest loop */
				iself->fLastErrorCode = result = TPollingClient_ProcessMessageBody(self);
				switch (result) {
				case SLIM_POLLING_E_NOMEM:
					/* need to stop polling */
					break;
				case SLIM_POLLING_E_OK:
#ifdef SLIM_CONFIG_3PN_POLLING_TIMEOUT_RETRY_COUNT
					iself->fRetryCount = 0;
#endif
					/* fall through */
				case SLIM_POLLING_E_CANCEL:
				case SLIM_POLLING_E_SAME:
				case SLIM_POLLING_E_NOTFOUND:
					sleep = iTPollingClient_PrepareForNext(iself);
					break;
				default:
					SLIM_ASSERT(slim_false);
					break;
				}
			}
		} else {/* SLIM_E_WOULDBLOCK, SLIM_E_IOSLEEP */
			sleep = SLIM_3PN_POLLING_MIN_SLEEP;
		}
		break;
	case SLIM_E_NOMEM:
		iself->fLastErrorCode = SLIM_POLLING_E_NOMEM;
		SLIM_DP(("TPollingClient_RecvState() : THTTPStream_ReceiveResponse() no memory."));
		break;
#ifdef SLIM_CONFIG_3PN_POLLING_TIMEOUT_RETRY_COUNT
	case SLIM_HTTP_E_REQTIMEDOUT:
	case SLIM_HTTP_E_RSPTIMEDOUT:
		iself->fRetryCount ++;
		/* fall through */
#endif
	default:
		sleep = iTPollingClient_PrepareForNext(iself);
		SLIM_DP(("TPollingClient_RecvState() : THTTPStream_ReceiveResponse() returned error(%d).", result));
		break;
	}

	if (result != SLIM_E_WOULDBLOCK && result != SLIM_E_IOSLEEP) {
		/* free the buffer */
		if (iself->fReceivedBuffer) {
			slim_memory_free(iself->fReceivedBuffer);
			iself->fReceivedBuffer = slim_nil;
		}
		if (iself->fReceivedData) {
			TString_Delete(iself->fReceivedData);
			iself->fReceivedData = slim_nil;
		}
	}
	TPollingClient_Unlock(self);
	TPollingClient_NotifyLastError(self);

	return sleep;
}

static slim_int
TPollingClient_NullState(TPollingClient self, slim_int in_state)
{
	return -1;
}

TPollingClient
PollingClient_New(slim_opaque in_ebl, TURLString in_url, TString in_name, TString in_type, slim_int in_period)
{
	TPollingClient self;
	iTPollingClient *iself;

	self = PollingClient_New0();
	if (self == slim_nil) {
		SLIM_DP(("PollingClient_New():handle alloc error"));
		return slim_nil;
	}
	iself = TPollingClient_Lock(self);

	iself->fEbl = in_ebl;
	iself->fStream = slim_nil;
	iself->fPollingURL = slim_nil;
	iself->fName = slim_nil;
	iself->fType = slim_nil;
	iself->fPeriod = in_period;
	iself->fLastErrorCode = SLIM_E_OK;
	iself->fReceivedData = slim_nil;
	iself->fReceivedBuffer = slim_nil;
	iself->fStateProc = TPollingClient_OpenState;
	iself->fTimeout = 0;
#ifdef SLIM_CONFIG_3PN_POLLING_TIMEOUT_RETRY_COUNT
	iself->fRetryCount = 0;
#endif

	iself->fPollingURL = URLString_NewUS(in_url);
	if (iself->fPollingURL == slim_nil) {
		SLIM_DP(("PollingClient_New():fPollingURL alloc error"));
		goto error_exit;
	}
	iself->fName = String_NewTS(in_name);
	if (iself->fName == slim_nil) {
		SLIM_DP(("PollingClient_New():fName alloc error"));
		goto error_exit;
	}
	iself->fType = String_NewTS(in_type);
	if (iself->fType == slim_nil) {
		SLIM_DP(("PollingClient_New():fType alloc error"));
		goto error_exit;
	}

	return self;
	
error_exit:
	if (iself->fPollingURL) {
		TURLString_Delete(iself->fPollingURL);
	}
	if (iself->fName) {
		TString_Delete(iself->fName);
	}
	if (iself->fType) {
		TString_Delete(iself->fType);
	}
	TPollingClient_Unlock(self);
	TPollingClient_Delete0(self);
	return slim_nil;

}

void
TPollingClient_Tidy(TPollingClient self)
{
	iTPollingClient *iself;

	iself = TPollingClient_Lock(self);
	SLIM_ASSERT(iself);

	if (iself->fStream) {
		THTTPStream_Delete(iself->fStream);
		iself->fStream = slim_nil;
	}
	if (iself->fPollingURL) {
		TURLString_Delete(iself->fPollingURL);
		iself->fPollingURL = slim_nil;
	}
	if (iself->fName) {
		TString_Delete(iself->fName);
		iself->fName = slim_nil;
	}
	if (iself->fType) {
		TString_Delete(iself->fType);
		iself->fType = slim_nil;
	}
	if (iself->fReceivedData) {
		TString_Delete(iself->fReceivedData);
		iself->fReceivedData = slim_nil;
	}
	if (iself->fReceivedBuffer) {
		slim_memory_free(iself->fReceivedBuffer);
		iself->fReceivedBuffer = slim_nil;
	}
	iself->fStateProc = slim_nil;
	iself->fPeriod = 0;
	iself->fLastErrorCode = SLIM_E_OK;
	iself->fTimeout = 0;
#ifdef SLIM_CONFIG_3PN_POLLING_TIMEOUT_RETRY_COUNT
	iself->fRetryCount = 0;
#endif

	TPollingClient_Unlock(self);
	TPollingClient_Delete0(self);
}

slim_int
TPollingClient_Update(TPollingClient self, TString in_name, TString in_type, slim_int in_period)
{
	iTPollingClient *iself;

	iself = TPollingClient_Lock(self);

	if (iself->fName) {
		TString_Delete(iself->fName);
	}
	iself->fName = String_NewTS(in_name);
	if (iself->fName == slim_nil) {
		SLIM_DP(("TPollingClient_Update():fName alloc error"));
		goto error_exit;
	}

	if (iself->fType) {
		TString_Delete(iself->fType);
	}
	iself->fType = String_NewTS(in_type);
	if (iself->fType == slim_nil) {
		SLIM_DP(("TPollingClient_Update():fType alloc error"));
		goto error_exit;
	}

	if (iself->fTimeout > 0) {
		iself->fTimeout += in_period - iself->fPeriod;
	}
	iself->fPeriod = in_period;

	TPollingClient_Unlock(self);
	return SLIM_E_OK;
error_exit:
	if (iself->fName) {
		TString_Delete(iself->fName);
		iself->fName = slim_nil;
	}
	TPollingClient_Unlock(self);
	return SLIM_E_NOMEM;
}

slim_int
TPollingClient_Progress(TPollingClient self)
{
	iTPollingClient *iself;
	slim_int sleep, cur_time;

	iself = TPollingClient_Lock(self);
	SLIM_ASSERT(iself);

	cur_time = slimGetTickCount();
	if (iself->fStateProc) {
		if (iself->fTimeout > 0) {
			if (cur_time >= iself->fTimeout) {
				iself->fTimeout = 0;/* reset */
				sleep = (*iself->fStateProc)(self, 0);
			} else {
				sleep = iself->fTimeout - cur_time;
			}
		} else {
			sleep = (*iself->fStateProc)(self, 0);
		}
	} else {
		/* error */
		SLIM_DP(("TPollingClient_Progress() : StateProc is null."));
		sleep = -1;
	}
	TPollingClient_Unlock(self);

	return sleep;
}

TURLString
TPollingClient_PollingURL(TPollingClient self)
{
	TURLString result;
	iTPollingClient *iself;

	iself = TPollingClient_Locate(self);
	SLIM_ASSERT(iself);
	result = iself->fPollingURL;
	TPollingClient_Unlocate(self);
	return result;
}

slim_int
TPollingClient_LastErrorCode(TPollingClient self)
{
	slim_int result;
	iTPollingClient *iself;

	iself = TPollingClient_Locate(self);
	SLIM_ASSERT(iself);
	result = iself->fLastErrorCode;
	TPollingClient_Unlocate(self);
	return result;
}
