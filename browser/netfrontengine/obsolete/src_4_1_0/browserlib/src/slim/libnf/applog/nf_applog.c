 /*
	nf_applog.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_APPLOG

#include <slim/private/nf/applog/nf_applog.h>
#include <slim/private/nf/applog/nf_applog_http.h>
#include <slim/private/nf/applog/nf_applog_xml.h>
#include <slim/nf/applog/nf_applog_peer.h>
#include <slim/nf/applog/pref0.h>
#include <slim/private/nf/applog/nf_applog_peer_test.h>

void
TAppLogManager_Wakeup(TAppLogManager *self)
{
	if (self->fWakeupCallback == slim_nil) {
		return;
	}
	(*self->fWakeupCallback)(self->fWakeupCallbackAux);
}

static void
TAppLogManager_HTTPWakeup(slim_opaque in_aux)
{
	TAppLogManager *self = (TAppLogManager *)in_aux;

	if (self->fOriginalHTTPWakeup != slim_nil) {
		(*self->fOriginalHTTPWakeup)(self->fOriginalHTTPWakeupAux);
	}
	if (self->fWakeupCallback != slim_nil) {
		(*self->fWakeupCallback)(self->fWakeupCallbackAux);
	}
}

SLIM_API void
TAppLogManager_SetPref(TAppLogManager *self, TAppLogManagerPrefSet *in_set)
{
	if (self == slim_nil || (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_PROGRESS) || (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_FINALIZE) || in_set == slim_nil) {
		return;
	}
	TAppLogManagerPref_Set(&self->fPref, in_set);
	TAppLogQueue_SetQuota(&self->fQueue, self->fPref.fQueueQuota);
}

void
TAppLogManager_SetNotifyDebugInfoCallback(TAppLogManager *self, AppLogManager_NotifyDebugInfoCallback in_callback)
{
	if (self == slim_nil || (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_PROGRESS) || (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_FINALIZE) || in_callback == slim_nil) {
		return;
	}
	self->fNotifyDebugInfoCallback = in_callback;
}

static void
TAppLogNotifyInfo_Tidy(TAppLogNotifyInfo *self, TAppLogManager *in_mgr)
{
	slim_memset(self, 0, sizeof(TAppLogNotifyInfo));
	self->fAppLogManager = in_mgr;
}

TString
AppLogManager_MakeFileName(TString in_id)
{
	TString file_name;
	TStringFormatCookie cookie;
	slim_bool ok;

	file_name = String_NewTS(in_id);
	if (file_name == slim_nil) {
		return slim_nil;
	}
	TString_StartFormat(file_name, &cookie);
	ok = TString_FormatCS(file_name, &cookie, SLIM_APPLOG_EXT_NAME);
	TString_EndFormat(file_name, &cookie);
	if (!ok) {
		TString_Delete(file_name);
		return slim_nil;
	}
	return file_name;
}

static void
TAppLogEntry_Tidy(TAppLogEntry *in_entry)
{
	if (in_entry->fId) {
		TString_Delete(in_entry->fId);
	}
	if (in_entry->fLogFileName) {
		TString_Delete(in_entry->fLogFileName);
	}
	if (in_entry->fURL) {
		TURLString_Delete(in_entry->fURL);
	}
	if (in_entry->fBlockBuf) {
		TAppLogBuffer_Delete0(in_entry->fBlockBuf);
	}
	slim_memset(in_entry, 0, sizeof(TAppLogEntry));
}

static slim_int
TAppLogManager_AddLogEntryByXMLItem(TAppLogManager *self, slim_pix in_tree_pix)
{
	slim_int ret;
	slim_pix entry_pix;
	TAppLogXMLParser *parser;
	TAppLogXMLTreeItem *item;
	TAppLogEntry *entry;

	parser = &self->fAppLogXMLParser;

	item = TAppLogXMLParser_TreeItemLock(parser, in_tree_pix);
	entry_pix = TAppLogManager_FindLogEntryById(self, item->uEntry.fId);
	TAppLogXMLParser_TreeItemUnlock(parser, in_tree_pix);
	if (entry_pix == slim_pix_nil) {
		entry_pix = TAppLogManager_LogEntryNew0(self);
		if (entry_pix == slim_pix_nil) {
			return SLIM_E_NOMEM;
		}
	}

	item = TAppLogXMLParser_TreeItemLock(parser, in_tree_pix);
	entry = TAppLogManager_LogEntryLock(self, entry_pix);

	TAppLogEntry_Tidy(entry);
	entry->fId = String_NewTS(item->uEntry.fId);
	if (entry->fId == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit;
	}
	entry->fLogFileName = AppLogManager_MakeFileName(entry->fId);
	if (entry->fLogFileName == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit;
	}
	entry->fURL = URLString_NewUS(item->uEntry.fURL);
	if (entry->fLogFileName == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit;
	}
	entry->fBlockBuf = AppLogBuffer_New0(self->fBlockSize);
	if (entry->fLogFileName == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit;
	}
	entry->fAlertSize = item->uEntry.fAlertSize;
	entry->fMaxSize = item->uEntry.fMaxSize;
	entry->fMinThreshold = item->uEntry.fMinThreshold;
	entry->fFileSizeCache = 0;
	entry->fSleepConnect = slim_false;
	entry->fSleepConnectTick = 0;

	ret = SLIM_E_OK;
	TAppLogManager_BlockBufferTidy(self, entry->fBlockBuf);
	TAppLogManager_ReadBlockBuffer(self, entry);/*ignore error*/

exit:
	TAppLogManager_LogEntryUnlock(self, entry_pix);
	TAppLogXMLParser_TreeItemUnlock(parser, in_tree_pix);

	if (ret == SLIM_E_OK) {
		TAppLogManager_ChainChildLast(self, self->fLogEntryRoot, entry_pix);
	} else {
		entry = TAppLogManager_LogEntryLock(self, entry_pix);
		TAppLogEntry_Tidy(entry);
		TAppLogManager_LogEntryUnlock(self, entry_pix);

		TAppLogManager_LogEntryRemove(self, entry_pix);
	}

	return ret;
}

SLIM_API slim_int
TAppLogManager_AddPreferenceXML(TAppLogManager *self, slim_char *in_buf, slim_int in_len)
{
	slim_int ret;
	slim_pix tree_pix;
	slim_pix entry_pix, next_entry_pix;
	TAppLogXMLParser *parser;

	if (self == slim_nil || (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_PROGRESS) || (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_FINALIZE) || in_buf == slim_nil || in_len < 0) {
		return SLIM_E_INVAL;
	}
	if (in_len == 0) {
		return SLIM_E_OK;
	}
	parser = &self->fAppLogXMLParser;
	ret = TAppLogXMLParser_Parse(parser, in_buf, in_len, SLIM_CHARSET_UTF_8);
	if (ret != SLIM_E_OK) {
		return ret;
	}
	/*Delete All TAppLogEntry*/
	entry_pix = TAppLogManager_FirstChild(self, self->fLogEntryRoot);
	while (entry_pix != slim_pix_nil) {
		TAppLogManager_TidyLogEntry(&self->fTree, entry_pix, (slim_opaque)self);
		next_entry_pix = TAppLogManager_Next(self, entry_pix);
		TAppLogManager_Remove(self, entry_pix);
		entry_pix = next_entry_pix;
	}

	/*Convert tree item to entry item*/
	tree_pix = TAppLogXMLParser_TreeFirstChild(parser, parser->fEntryRootPix);
	while (tree_pix != slim_pix_nil) {
		ret = TAppLogManager_AddLogEntryByXMLItem(self, tree_pix);
		if (ret != SLIM_E_OK) {
			break;
		}
		tree_pix = TAppLogXMLParser_TreeNext(parser, tree_pix);
	}
	return ret;
}

void
TAppLogManager_TidyLogEntry(TTree *self, slim_pix in_pix, slim_opaque in_arg)
{
	TAppLogManager *mgr;
	TAppLogEntry *entry;

	mgr = (TAppLogManager *)in_arg;
	if (in_pix == mgr->fLogEntryRoot) {
		return;
	}
	entry = (TAppLogEntry *)TTree_LockItem(self, in_pix);
	SLIM_ASSERT(entry->fId != slim_nil);
	SLIM_ASSERT(entry->fLogFileName != slim_nil);
	SLIM_ASSERT(entry->fURL != slim_nil);
	SLIM_ASSERT(entry->fBlockBuf != slim_nil);

	TAppLogEntry_Tidy(entry);

	TTree_UnlockItem(self, in_pix);
}

#ifdef SLIM_CONFIG_DEBUG
SLIM_PRIVATE SLIM_ROM slim_char *cSlim_ReasonStr[] =
{
	SLIM_T("SLIM_APPLOG_REQUEST_UPDATE_BY_APP"),
	SLIM_T("SLIM_APPLOG_REQUEST_UPDATE_BY_ALERT_SIZE_OVER"),
	SLIM_T("SLIM_APPLOG_REQUEST_UPDATE_BY_MAX_SIZE"),
	SLIM_T("SLIM_APPLOG_REQUEST_UPDATE_BY_CONNECT_CHANCE"),
	SLIM_T("SLIM_APPLOG_REQUEST_UPDATE_BYS")
};

static slim_char *
reason_to_str(slim_int in_reason)
{
	return (slim_char *)cSlim_ReasonStr[in_reason];
}
#endif

static slim_bool
TAppLogManager_QueryUpdateStart(TAppLogManager *self)
{
	TAppLogNotifyInfo info;

	if (self->fNotifyInfoCallback == slim_nil) {
		APPLOG_DP(("AppLog: ERROR: TAppLogManager_QueryUpdateStart self->fNotifyInfoCallback is nil"));
		return slim_false;
	}
	APPLOG_DP(("AppLog: INFO: TAppLogManager_QueryUpdateStart: send SLIM_APPLOG_MNGR_QUERY_UPDATE_START to application. reason is %s", reason_to_str(self->fRequestUpdateReason)));
	TAppLogNotifyInfo_Tidy(&info, self);
	info.fType = SLIM_APPLOG_MNGR_QUERY_UPDATE_START;
	info.u.QueryUpdate.fReason = self->fRequestUpdateReason;
	(*self->fNotifyInfoCallback)(self->fNotifyInfoCallbackAux, &info);
	return slim_true;
}

#ifdef SLIM_CONFIG_DEBUG
SLIM_PRIVATE SLIM_ROM slim_char *cSlim_AppLogNotifyInfoTypeStr[] =
{
	SLIM_T("SLIM_APPLOG_MNGR_QUERY_UPDATE_START"),
	SLIM_T("SLIM_APPLOG_MNGR_NOTIFY_AUTH_NOTFOUND_ERROR"),
	SLIM_T("SLIM_APPLOG_MNGR_NOTIFY_BUFFER_ERROR"),
	SLIM_T("SLIM_APPLOG_MNGR_NOTIFY_HTTP_ERROR"),
	SLIM_T("SLIM_APPLOG_MNGR_NOTIFY_HTTP_STATUS_CODE_ERROR"),
	SLIM_T("SLIM_APPLOG_MNGR_NOTIFY_UPDATE_ABORTED"),
	SLIM_T("SLIM_APPLOG_MNGR_NOTIFY_UPDATE_END")
};

static slim_char *
type_to_str(slim_int in_type)
{
	return (slim_char *)cSlim_AppLogNotifyInfoTypeStr[in_type];
}
#endif

static slim_bool
TAppLogManager_NotifyInfo(TAppLogManager *self, slim_int in_type)
{
	TAppLogNotifyInfo info;

	if (self->fNotifyInfoCallback == slim_nil) {
		APPLOG_DP(("AppLog: ERROR: TAppLogManager_NotifyInfo: self->fNotifyInfoCallback is nil"));
		return slim_false;
	}
	APPLOG_DP(("AppLog: INFO: TAppLogManager_NotifyInfo: send %s to application", type_to_str(in_type)));
	TAppLogNotifyInfo_Tidy(&info, self);
	info.fType = in_type;
	(*self->fNotifyInfoCallback)(self->fNotifyInfoCallbackAux, &info);
	return slim_true;
}

static slim_bool
TAppLogManager_NotifyError(TAppLogManager *self, slim_int in_type)
{
	return TAppLogManager_NotifyInfo(self, in_type);
}

void
TAppLogManager_AuthNotFoundError(TAppLogManager *self, TURLString in_url)
{
	TAppLogNotifyInfo info;

	if (self->fNotifyInfoCallback == slim_nil) {
		APPLOG_DP(("AppLog: ERROR: TAppLogManager_NotifyHTTPError self->fNotifyInfoCallback is nil"));
		return;
	}
#ifdef SLIM_CONFIG_DEBUG
	{
		slim_char *url;
		url = TURLString_Locate(in_url);
		APPLOG_DP(("AppLog: INFO: TAppLogManager_AuthNotFoundError: url=%s", url));
		TURLString_Unlocate(in_url);
	}
#endif
	TAppLogNotifyInfo_Tidy(&info, self);
	info.fType = SLIM_APPLOG_MNGR_NOTIFY_AUTH_NOTFOUND_ERROR;
	info.u.AuthNotFoundError.fURL = in_url;
	(*self->fNotifyInfoCallback)(self->fNotifyInfoCallbackAux, &info);
}

void
TAppLogManager_NotifyHTTPError(TAppLogManager *self, TString in_id, slim_int in_error_code, TURLString in_url)
{
	TAppLogNotifyInfo info;

	if (self->fNotifyInfoCallback == slim_nil) {
		APPLOG_DP(("AppLog: ERROR: TAppLogManager_NotifyHTTPError self->fNotifyInfoCallback is nil"));
		return;
	}
#ifdef SLIM_CONFIG_DEBUG
	{
		slim_char *id, *url;
		id = TString_Locate(in_id);
		url = TURLString_Locate(in_url);
		APPLOG_DP(("AppLog: INFO: TAppLogManager_NotifyHTTPError: id=%s, error_code=%d, url=%s", id, in_error_code, url));
		TString_Unlocate(in_id);
		TURLString_Unlocate(in_url);
	}
#endif
	TAppLogNotifyInfo_Tidy(&info, self);
	info.fType = SLIM_APPLOG_MNGR_NOTIFY_HTTP_ERROR;
	info.u.HTTPError.fId = in_id;
	info.u.HTTPError.fErrorCode = in_error_code;
	info.u.HTTPError.fURL = in_url;
	(*self->fNotifyInfoCallback)(self->fNotifyInfoCallbackAux, &info);
}

void
TAppLogManager_NotifyHTTPStatusCodeError(TAppLogManager *self, TString in_id, slim_int in_status_code, TURLString in_url)
{
	TAppLogNotifyInfo info;

	if (self->fNotifyInfoCallback == slim_nil) {
		APPLOG_DP(("AppLog: ERROR: TAppLogManager_NotifyHTTPStatusCodeError self->fNotifyInfoCallback is nil"));
		return;
	}
#ifdef SLIM_CONFIG_DEBUG
	{
		slim_char *id, *url;
		id = TString_Locate(in_id);
		url = TURLString_Locate(in_url);
		APPLOG_DP(("AppLog: INFO: TAppLogManager_NotifyHTTPStatusCodeError: id=%s, status_code=%d, url=%s", id, in_status_code, url));
		TString_Unlocate(in_id);
		TURLString_Unlocate(in_url);
	}
#endif
	TAppLogNotifyInfo_Tidy(&info, self);
	info.fType = SLIM_APPLOG_MNGR_NOTIFY_HTTP_STATUS_CODE_ERROR;
	info.u.HTTPStatusCodeError.fId = in_id;
	info.u.HTTPStatusCodeError.fStatusCode = in_status_code;
	info.u.HTTPStatusCodeError.fURL = in_url;
	(*self->fNotifyInfoCallback)(self->fNotifyInfoCallbackAux, &info);
}

SLIM_API void
TAppLogManager_ReplyToQueryUpdate(TAppLogManager *self, slim_bool in_ok)
{
	if (self == slim_nil) {
		return;
	}
	if (self->fState != SLIM_APPLOG_MNGR_STATE_REPLY_WAITING) {
		return;
	}
	if (in_ok) {
		self->fState = SLIM_APPLOG_MNGR_STATE_BUFFER_FLUSH;
	} else {
		self->fState = SLIM_APPLOG_MNGR_STATE_REPLY_CANCELED;
	}
	APPLOG_DP(("AppLog: INFO: TAppLogManager_ReplyToQueryUpdate: in_ok=%d", in_ok));
	TAppLogManager_Wakeup(self);
}

SLIM_API void
TAppLogManager_RequestUpdate(TAppLogManager *self, slim_int in_reason)
{
	if (self == slim_nil || (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_FINALIZE)) {
		return;
	}
	if (in_reason < 0 || SLIM_APPLOG_REQUEST_UPDATE_BYS <= in_reason) {
		return;
	}
	if (self->fState != SLIM_APPLOG_MNGR_STATE_LOG_WRITING) {
		/*Already it is in update phase*/
		return;
	}
	if (self->fFlag & SLIM_APPLOG_MNGR_FLAG_REQUEST_UPDATE) {
		return;
	}
	self->fFlag |= SLIM_APPLOG_MNGR_FLAG_REQUEST_UPDATE;
	self->fRequestUpdateReason = in_reason;
	APPLOG_DP(("AppLog: INFO: TAppLogManager_RequestUpdate: in_reason=%d", in_reason));
	TAppLogManager_Wakeup(self);
}

SLIM_API void
TAppLogManager_SetNotifyInfoCallback(TAppLogManager *self, AppLogManager_NotifyInfoCallback in_callback, slim_opaque in_aux)
{
	if (self == slim_nil || (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_PROGRESS) || (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_FINALIZE) || in_callback == slim_nil) {
		return;
	}
	self->fNotifyInfoCallback = in_callback;
	self->fNotifyInfoCallbackAux = in_aux;
}

SLIM_API void
TAppLogManager_Abort(TAppLogManager *self)
{
	if (self == slim_nil) {
		return;
	}
	self->fFlag |= SLIM_APPLOG_MNGR_FLAG_ABORT;
	APPLOG_DP(("AppLog: INFO: TAppLogManager_Abort: send SLIM_APPLOG_MNGR_QUERY_UPDATE_START to application"));
	TAppLogManager_Wakeup(self);
}

SLIM_API void
TAppLogManager_DoAbort(TAppLogManager *self)
{
	TAppLogEntry *entry;

	if (self->fState == SLIM_APPLOG_MNGR_STATE_LOG_WRITING) {
		return;
	}
	if (self->fState == SLIM_APPLOG_MNGR_STATE_QUERY_UPDATING) {
		self->fState = SLIM_APPLOG_MNGR_STATE_LOG_WRITING;
		return;
	}

	switch(self->fState) {
	case SLIM_APPLOG_MNGR_STATE_REPLY_WAITING:
	case SLIM_APPLOG_MNGR_STATE_REPLY_CANCELED:
	case SLIM_APPLOG_MNGR_STATE_BUFFER_FLUSH:
		SLIM_ASSERT(self->fSendingEntryPix == slim_pix_nil);
		break;
	case SLIM_APPLOG_MNGR_STATE_PREPARE_SENDING:
		break;
	case SLIM_APPLOG_MNGR_STATE_DATA_SENDING:
	case SLIM_APPLOG_MNGR_STATE_RSP_RECEIVING:
	case SLIM_APPLOG_MNGR_STATE_RSP_RECIEVED:
		TAppLogManager_SendFinalize(self);

		entry = TAppLogManager_LogEntryLock(self, self->fSendingEntryPix);
		entry->fSleepConnect = slim_false;
		TAppLogManager_LogEntryUnlock(self, self->fSendingEntryPix);

		self->fSendingEntryPix = slim_pix_nil;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TAppLogManager_NotifyInfo(self, SLIM_APPLOG_MNGR_NOTIFY_UPDATE_ABORTED);
	self->fState = SLIM_APPLOG_MNGR_STATE_LOG_WRITING;
}

static void
TAppLogManager_Progress_CheckMinThreshold(TAppLogManager *self)
{
	slim_pix pix;
	TAppLogEntry *entry;
	slim_bool found;

	found = slim_false;
	pix = TAppLogManager_FirstChild(self, self->fLogEntryRoot);
	while (pix != slim_pix_nil) {
		entry = TAppLogManager_LogEntryLock(self, pix);
		if (entry->fMinThreshold < 0) {
			found = slim_true;
		} else {
			if (entry->fMinThreshold <= entry->fFileSizeCache) {
				found = slim_true;
			}
		}
		TAppLogManager_LogEntryUnlock(self, pix);
		if (found) {
			break;
		}
		pix = TAppLogManager_Next(self, pix);
	}
	if (found) {
		self->fState = SLIM_APPLOG_MNGR_STATE_QUERY_UPDATING;
	} else {
		APPLOG_DP(("AppLog: INFO: TAppLogManager_Progress_CheckMinThreshold: RequestUpdate is canceled by minthreshold"));
		self->fState = SLIM_APPLOG_MNGR_STATE_LOG_WRITING;		
	}
}

static slim_int
TAppLogManager_Progress_WriteLog(TAppLogManager *self)
{
	slim_int ret, sleep;

	ret = TAppLogManager_WriteLog(self, slim_true/*in_flush*/);
	if (ret == SLIM_E_OK) {
		/*no item in queue*/
		sleep = SLIM_INT_MAX;
	} else {
		SLIM_ASSERT(ret == SLIM_E_WOULDBLOCK || ret == SLIM_E_GENERIC);
		sleep = 0;
	}
	return sleep;
}

static slim_int
TAppLogManager_Progress_QueryUpdating(TAppLogManager *self)
{
	slim_bool ok;

	self->fState = SLIM_APPLOG_MNGR_STATE_REPLY_WAITING;
	ok = TAppLogManager_QueryUpdateStart(self);
	if (!ok) {
		/*no callback is registered. Then go to next state automatically*/
		self->fState = SLIM_APPLOG_MNGR_STATE_BUFFER_FLUSH;
	}
	return 0;
}

static slim_int
TAppLogManager_Progress_ReplyCanceled(TAppLogManager *self)
{
	TAppLogManager_NotifyInfo(self, SLIM_APPLOG_MNGR_NOTIFY_UPDATE_END);
	self->fState = SLIM_APPLOG_MNGR_STATE_LOG_WRITING;
	return 0;
}

static slim_int
TAppLogManager_Progress_FlushAllBuffer(TAppLogManager *self)
{
	slim_int ret;

	TAppLogManager_WriteLog(self, slim_false/*in_flush*/);
	ret = TAppLogManager_FlushAllBuffer(self);
	if (ret == SLIM_E_GENERIC) {
		TAppLogManager_NotifyError(self, SLIM_APPLOG_MNGR_NOTIFY_BUFFER_ERROR);
		TAppLogManager_NotifyInfo(self, SLIM_APPLOG_MNGR_NOTIFY_UPDATE_END);
		self->fState = SLIM_APPLOG_MNGR_STATE_LOG_WRITING;
	} else {
		SLIM_ASSERT(ret == SLIM_E_OK);
		self->fState = SLIM_APPLOG_MNGR_STATE_PREPARE_SENDING;
	}
	return 0;
}

static slim_int
TAppLogManager_Progress_PrepareSending(TAppLogManager *self)
{
	TAppLogEntry *entry;
	slim_int ret;

	if (self->fSendingEntryPix == slim_pix_nil) {
		self->fSendingEntryPix = TAppLogManager_FirstChild(self, self->fLogEntryRoot);
	} else {
		self->fSendingEntryPix = TAppLogManager_Next(self, self->fSendingEntryPix);
	}
	if (self->fSendingEntryPix == slim_pix_nil) {
		/*no entry to process*/
		TAppLogManager_NotifyInfo(self, SLIM_APPLOG_MNGR_NOTIFY_UPDATE_END);
		self->fState = SLIM_APPLOG_MNGR_STATE_LOG_WRITING;
		return 0;
	}
	ret = TAppLogManager_SendInitialize(self, self->fSendingEntryPix);
	if (ret == SLIM_E_OK) {
		self->fState = SLIM_APPLOG_MNGR_STATE_DATA_SENDING;
		return 0;
	} else {
		entry = TAppLogManager_LogEntryLock(self, self->fSendingEntryPix);
		if (self->fRequestUpdateReason == SLIM_APPLOG_REQUEST_UPDATE_BY_MAX_SIZE) {
			entry->fSleepConnect = slim_true;
			entry->fSleepConnectTick = slimGetTickCount();
		}
		TAppLogManager_LogEntryUnlock(self, self->fSendingEntryPix);
		/*skip error entry. try next entry*/
		return 0;
	}
}

static slim_int
TAppLogManager_Progress_DataSending(TAppLogManager *self)
{
	slim_int ret, sleep;
	TAppLogEntry *entry;

	ret = TAppLogManager_DataSend(self, &sleep);
	switch (ret) {
	case SLIM_E_OK:
		self->fState = SLIM_APPLOG_MNGR_STATE_RSP_RECEIVING;
		SLIM_ASSERT(sleep == 0);
		break;
	case SLIM_E_WOULDBLOCK:
		/*nothing to do*/
		SLIM_ASSERT(sleep == 0);
		break;
	case SLIM_E_IOSLEEP:
		SLIM_ASSERT(sleep == SLIM_INT_MAX);
		break;
	default:/* error */
		entry = TAppLogManager_LogEntryLock(self, self->fSendingEntryPix);
		if (self->fRequestUpdateReason == SLIM_APPLOG_REQUEST_UPDATE_BY_MAX_SIZE) {
			entry->fSleepConnect = slim_true;
			entry->fSleepConnectTick = slimGetTickCount();
		}
		TAppLogManager_NotifyHTTPError(self, entry->fId, ret, entry->fURL);
		TAppLogManager_LogEntryUnlock(self, self->fSendingEntryPix);

		/*error. skip current entry*/
		TAppLogManager_SendFinalize(self);
		self->fState = SLIM_APPLOG_MNGR_STATE_PREPARE_SENDING;
		sleep = 0;
	}
	return sleep;
}

static slim_int
TAppLogManager_Progress_RspReceiving(TAppLogManager *self)
{
	slim_int ret, sleep;
	TAppLogEntry *entry;

	ret = TAppLogManager_ReceiveResponse(self, &sleep);
	switch (ret) {
	case SLIM_E_OK:
		self->fState = SLIM_APPLOG_MNGR_STATE_RSP_RECIEVED;
		SLIM_ASSERT(sleep == 0);
		break;
	case SLIM_E_WOULDBLOCK:
		/*nothing to do*/
		SLIM_ASSERT(sleep == 0);
		break;
	case SLIM_E_IOSLEEP:
		SLIM_ASSERT(sleep == SLIM_INT_MAX);
		break;
	default:/*error*/
		entry = TAppLogManager_LogEntryLock(self, self->fSendingEntryPix);
		if (self->fRequestUpdateReason == SLIM_APPLOG_REQUEST_UPDATE_BY_MAX_SIZE) {
			entry->fSleepConnect = slim_true;
			entry->fSleepConnectTick = slimGetTickCount();
		}
		TAppLogManager_NotifyHTTPError(self, entry->fId, ret, entry->fURL);
		TAppLogManager_LogEntryUnlock(self, self->fSendingEntryPix);
		/*error. skip current entry*/
		TAppLogManager_SendFinalize(self);
		self->fState = SLIM_APPLOG_MNGR_STATE_PREPARE_SENDING;
		sleep = 0;
		break;
	}
	return sleep;
}

static void
TAppLogManager_NotifyDebugInfo_ServerUpdated(TAppLogManager *self)
{
	TAppLogNotifyDebugInfo info;

	if (self->fNotifyDebugInfoCallback == slim_nil) {
		return;
	}
	info.fType = SLIM_APPLOG_DEBUG_INFO_SERVER_UPDATED;
	(*self->fNotifyDebugInfoCallback)(&info);
}

static void
TAppLogManager_CheckResponse(TAppLogManager *self)
{
	slim_char *fname;
	slim_int code, ret;
	TAppLogEntry *entry;
	iTAppLogManagerSendContext *iCtx;

	iCtx = TAppLogManagerSendContext_Locate(self->fCtx);
	code = THTTPStream_GetStatusCode(iCtx->fHTTPStream);
	TAppLogManagerSendContext_Unlocate(self->fCtx);

	TAppLogManager_SendFinalize(self);

	entry = TAppLogManager_LogEntryLock(self, self->fSendingEntryPix);
	if (code == SLIM_HTTP_CODE_OK) {
#ifdef SLIM_CONFIG_DEBUG
		{
			slim_char *id;
			id = TString_Locate(entry->fId);
			APPLOG_DP(("AppLog: INFO: TAppLogManager_CheckResponse: 200OK log of id=%s is sended to server successfully", id));
			TString_Unlocate(entry->fId);
		}
#endif

		/*delete sended log file*/
		fname = TString_Lock(entry->fLogFileName);
		ret = slimFileDeletePeer(fname);
		if (ret == SLIM_E_OK) {
			entry->fFileSizeCache = 0;
		}
		TString_Unlock(entry->fLogFileName);

		entry->fSleepConnect = slim_false;

		TAppLogManager_NotifyDebugInfo_ServerUpdated(self);
	} else {
		if (self->fRequestUpdateReason == SLIM_APPLOG_REQUEST_UPDATE_BY_MAX_SIZE) {
			entry->fSleepConnect = slim_true;
			entry->fSleepConnectTick = slimGetTickCount();
		}

		TAppLogManager_NotifyHTTPStatusCodeError(self, entry->fId, code, entry->fURL);
	}
	TAppLogManager_LogEntryUnlock(self, self->fSendingEntryPix);
}

static slim_int
TAppLogManager_Progress_RspReceived(TAppLogManager *self)
{
	TAppLogManager_CheckResponse(self);
	self->fState = SLIM_APPLOG_MNGR_STATE_PREPARE_SENDING;/*try next*/
	return 0;
}

SLIM_API slim_int
TAppLogManager_Progress(TAppLogManager *self)
{
	slim_int sleep;

	if (self == slim_nil || (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_PROGRESS) || (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_FINALIZE)) {
		return SLIM_E_INVAL;
	}
	self->fFlag |= SLIM_APPLOG_MNGR_FLAG_IN_PROGRESS;

	if (self->fFlag & SLIM_APPLOG_MNGR_FLAG_REQUEST_UPDATE) {
		self->fFlag &= ~SLIM_APPLOG_MNGR_FLAG_REQUEST_UPDATE;
		TAppLogManager_Progress_CheckMinThreshold(self);
	}
	if (self->fFlag & SLIM_APPLOG_MNGR_FLAG_ABORT) {
		self->fFlag &= ~SLIM_APPLOG_MNGR_FLAG_ABORT;
		TAppLogManager_DoAbort(self);
	}
	switch(self->fState) {
	case SLIM_APPLOG_MNGR_STATE_LOG_WRITING:
		sleep = TAppLogManager_Progress_WriteLog(self);
		break;
	case SLIM_APPLOG_MNGR_STATE_QUERY_UPDATING:
		sleep = TAppLogManager_Progress_QueryUpdating(self);
		break;
	case SLIM_APPLOG_MNGR_STATE_REPLY_WAITING:
		sleep = SLIM_INT_MAX;
		break;
	case SLIM_APPLOG_MNGR_STATE_REPLY_CANCELED:
		sleep = TAppLogManager_Progress_ReplyCanceled(self);
		break;
	case SLIM_APPLOG_MNGR_STATE_BUFFER_FLUSH:
		sleep = TAppLogManager_Progress_FlushAllBuffer(self);
		break;
	case SLIM_APPLOG_MNGR_STATE_PREPARE_SENDING:
		sleep = TAppLogManager_Progress_PrepareSending(self);
		break;
	case SLIM_APPLOG_MNGR_STATE_DATA_SENDING:
		sleep = TAppLogManager_Progress_DataSending(self);
		break;
	case SLIM_APPLOG_MNGR_STATE_RSP_RECEIVING:
		sleep = TAppLogManager_Progress_RspReceiving(self);
		break;
	case SLIM_APPLOG_MNGR_STATE_RSP_RECIEVED:
		sleep = TAppLogManager_Progress_RspReceived(self);
		break;
	default:
		SLIM_ASSERT(slim_false);
		sleep = SLIM_INT_MAX;
		break;
	}

	self->fFlag &= ~SLIM_APPLOG_MNGR_FLAG_IN_PROGRESS;
	return sleep;
}

SLIM_API slim_bool
TAppLogManager_Initialize(TAppLogManager *self, TAppLogManagerInitInfo *in_init_info)
{
	slim_bool ok;
	iTAppLogManagerSendContext *iCtx;
	TAppLogManagerPrefSet pref_set;

	if (self == slim_nil || in_init_info == slim_nil || in_init_info->fHTTPStreamClass == slim_nil || in_init_info->fWakeupCallback == slim_nil) {
		return slim_false;
	}

	slim_memset(self, 0, sizeof(TAppLogManager));
	self->fState = SLIM_APPLOG_MNGR_STATE_LOG_WRITING;
	self->fBlockSize = SLIM_APPLOG_BSIZE;
	self->fHTTPStreamClass = in_init_info->fHTTPStreamClass;
	self->fOriginalHTTPWakeup = self->fHTTPStreamClass->fCallbackProc;
	self->fOriginalHTTPWakeupAux = self->fHTTPStreamClass->fCallbackAux;
	HTTPStream_SetWakeUpCallback(self->fHTTPStreamClass, (HTTPStreamWakeUpCallbackProc)TAppLogManager_HTTPWakeup, (slim_opaque)self);
	self->fWakeupCallback = in_init_info->fWakeupCallback;
	self->fWakeupCallbackAux = in_init_info->fWakeupCallbackAux;
	self->fSendingEntryPix = slim_pix_nil;

	self->fCtx = AppLogManagerSendContext_New0(sizeof(iTAppLogManagerSendContext));
	if (self->fCtx == slim_nil) {
		return slim_false;
	}
	iCtx = TAppLogManagerSendContext_Locate(self->fCtx);
	iCtx->fDesc = -1;
	TAppLogManagerSendContext_Unlocate(self->fCtx);

	TAppLogManagerPref_Initialize(&self->fPref);
	TAppLogManagerPrefSet_SetDefaultValue(&pref_set);
	TAppLogManagerPref_Set(&self->fPref, &pref_set);

	ok = TAppLogQueue_Initialize(&self->fQueue);
	if (!ok) {
		goto error_0;
	}
	ok = TTree_Initialize(&self->fTree);
	if (!ok) {
		goto error_1;
	}
	self->fLogEntryRoot = TTree_NewItem(&self->fTree, 1);
	if (self->fLogEntryRoot == slim_nil) {
		goto error_1;
	}

	self->fPreSendBuf = AppLogBuffer_New0(self->fBlockSize);
	if (self->fPreSendBuf == slim_nil) {
		goto error_2;
	}
	self->fSendBuf = AppLogBuffer_New0(self->fBlockSize);
	if (self->fSendBuf == slim_nil) {
		goto error_3;
	}

	ok = TAppLogXMLTree_Initialize(&self->fAppLogXMLTree);
	if (!ok) {
		goto error_4;
	}
	AppLogXMLParser_Initialize(&self->fAppLogXMLParserClass);
	ok = TAppLogXMLParser_Initialize(&self->fAppLogXMLParser, &self->fAppLogXMLParserClass, &self->fAppLogXMLTree);
	if (!ok) {
		goto error_5;
	}

	return slim_true;

error_5:
	AppLogXMLParser_Finalize(&self->fAppLogXMLParserClass);
	TAppLogXMLTree_Finalize(&self->fAppLogXMLTree);
error_4:
	TAppLogBuffer_Delete0(self->fSendBuf);
error_3:
	TAppLogBuffer_Delete0(self->fPreSendBuf);
error_2:
	TTree_Finalize(&self->fTree);
error_1:
	TAppLogQueue_Finalize(&self->fQueue);
error_0:
	TAppLogManagerPref_Finalize(&self->fPref);
	TAppLogManagerSendContext_Delete0(self->fCtx);
	return slim_false;
}

SLIM_API void
TAppLogManager_Finalize(TAppLogManager *self)
{
	if (self == slim_nil || (self->fFlag & SLIM_APPLOG_MNGR_FLAG_IN_FINALIZE)) {
		return;
	}
	self->fFlag |= SLIM_APPLOG_MNGR_FLAG_IN_FINALIZE;

	/*NOTE! DoAbort() may call callback function*/
	TAppLogManager_DoAbort(self);
	/*Ugh! Dirty trick. wakeup may called in TAppLogManager_FlushAllBuffer*/
	self->fWakeupCallback = slim_nil;
	TAppLogManager_WriteLog(self, slim_false/*in_flush*/);
	TAppLogManager_FlushAllBuffer(self);
	TAppLogManager_LogEntryTidyRemove(self);

	TAppLogXMLParser_Finalize(&self->fAppLogXMLParser);
	AppLogXMLParser_Finalize(&self->fAppLogXMLParserClass);
	TAppLogXMLTree_Finalize(&self->fAppLogXMLTree);
	TAppLogBuffer_Delete0(self->fSendBuf);
	TAppLogBuffer_Delete0(self->fPreSendBuf);
	TTree_Finalize(&self->fTree);
	TAppLogQueue_Finalize(&self->fQueue);
	TAppLogManagerPref_Finalize(&self->fPref);
	TAppLogManagerSendContext_Delete0(self->fCtx);

	self->fFlag &= ~SLIM_APPLOG_MNGR_FLAG_IN_FINALIZE;
}

#else
typedef slim_int avoid_compile_error;

#endif /* SLIM_CONFIG_USE_APPLOG */

#ifdef SLIM_APPLOG_USE_UNITTEST
#define NF_APPLOG_TEST_INTERNAL
#include <libnf/applog/test/nf_applog_test_internal.c>
#undef NF_APPLOG_TEST_INTERNAL
#endif
