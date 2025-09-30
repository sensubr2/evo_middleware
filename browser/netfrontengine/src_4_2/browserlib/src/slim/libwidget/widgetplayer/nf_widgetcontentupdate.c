/*
	nf_widgetcontentupdate.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  nf_widgetcontentupdate.c
 */

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
#include <slim/private/widget/widgetplayer/widget/widgetcontentupdate.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>


/* TWidgetWidgetInfo */

#define SLIM_WIDGET_DEFAULT_READ_FILE_CHUNK_SIZE	4096

enum {
	SLIM_WIDGET_UPDATE_WIDGET_STATE_NONE = 0,
	SLIM_WIDGET_UPDATE_WIDGET_STATE_OPEN_PACKAGE,
	SLIM_WIDGET_UPDATE_WIDGET_STATE_READ_PACKAGE,
	SLIM_WIDGET_UPDATE_WIDGET_STATE_CLOSE_PACKAGE,
	SLIM_WIDGET_UPDATE_WIDGET_STATE_DONE,
	SLIM_WIDGET_UPDATE_WIDGET_STATES
};

struct TWidgetWidgetInfo_ {
	slim_opaque fStorage;
	slim_opaque fNodeId;
	TString fContentId;
	TString fTitle;
	TString fVersion;
	TURLString fDistributeURL;
	slim_int fCheckMethod;
	TString fHashHex;
	slim_bool fUpdated;
	slim_int fState;
	slim_opaque fPackageHandle;
	TMD fMD;
	slim_bool fCalculatedHash;
	slim_int fErrorCode;
	/* Update Info */
	TString fUpdateVersion;
	slim_int fUpdateStatus;
	TURLString fUpdateURL;
	slim_int fBlackListedStatus;
	slim_int fFalsifiedStatus;
};
typedef struct TWidgetWidgetInfo_ TWidgetWidgetInfo;

static slim_int TWidgetWidgetInfo_Initialize(TWidgetWidgetInfo *self, TBrowser *in_browser, slim_opaque in_storage, slim_opaque in_node_id, TWidgetContentInfo *in_info, slim_int in_method);
static void TWidgetWidgetInfo_Finalize(TWidgetWidgetInfo *self);
static slim_int TWidgetWidgetInfo_Progress(TWidgetWidgetInfo *self);
static void TWidgetWidgetInfo_Abort(TWidgetWidgetInfo *self);


static TString
String_NewHexSS(slim_char *in_s, slim_int in_len, slim_bool in_upper)
{
	TString obj;
	slim_int len;
	
	len = slim_format_binary(slim_nil, in_s, in_len, in_upper);
	obj = String_NewSS(slim_nil, len);
	if (obj == slim_nil) {
		return slim_nil;
	}
	slim_format_binary(TString_Lock(obj), in_s, in_len, in_upper);
	TString_Unlock(obj);
	return obj;
}

#define String_NewHexLowerSS(s, len) String_NewHexSS((s), (len), slim_false)
#define String_NewHexUpperSS(s, len) String_NewHexSS((s), (len), slim_true)


static slim_int
TWidgetWidgetInfo_Initialize(TWidgetWidgetInfo *self, TBrowser *in_browser, slim_opaque in_storage,
							 slim_opaque in_node_id, TWidgetContentInfo *in_info, slim_int in_method)
{
	slim_int result;

	if (!in_browser) {
		return SLIM_E_INVAL;
	}
	if (!in_storage) {
		return SLIM_E_INVAL;
	}

	if (!in_info) {
		return SLIM_E_INVAL;
	}
	if (!in_info->fContentId || in_info->fContentIdLen <= 0) {
		return SLIM_E_INVAL;
	}
	if (!in_info->fTitle || in_info->fTitleLen < 0) {
		return SLIM_E_INVAL;
	}
	if (!in_info->fVersion || in_info->fVersionLen < 0) {
		return SLIM_E_INVAL;
	}
	if (!in_info->fDistributeURL || in_info->fDistributeURLLen <= 0) {
		return SLIM_E_INVAL;
	}

	slim_memset(self, 0, sizeof(TWidgetWidgetInfo));

	self->fStorage = in_storage;
	self->fNodeId = in_node_id;

	self->fContentId = String_NewSS(in_info->fContentId, in_info->fContentIdLen);
	if (!self->fContentId) {
		result = SLIM_E_NOMEM;
		goto error;
	}
	self->fTitle = String_NewSS(in_info->fTitle, in_info->fTitleLen);
	if (!self->fTitle) {
		result = SLIM_E_NOMEM;
		goto error;
	}
	self->fVersion = String_NewSS(in_info->fVersion, in_info->fVersionLen);
	if (!self->fVersion) {
		result = SLIM_E_NOMEM;
		goto error;
	}

	self->fDistributeURL = URLString_NewSS(in_info->fDistributeURL, in_info->fDistributeURLLen);
	if (!self->fDistributeURL) {
		result = SLIM_E_NOMEM;
		goto error;
	}
	switch (URLSchemeInfo_URLSchemeID(TBrowser_URLSchemeInfoClass(in_browser), self->fDistributeURL)) {
	case SLIM_HTTP_SCHEME_HTTP:
	case SLIM_HTTP_SCHEME_HTTPS:
		break;
	default:
		result = SLIM_E_INVAL;
		goto error;
	}

	self->fCheckMethod = in_method;
	self->fHashHex = slim_nil;
	self->fUpdated = slim_false;
	self->fState = SLIM_WIDGET_UPDATE_WIDGET_STATE_NONE;

	self->fCalculatedHash = slim_false;
	self->fErrorCode = SLIM_E_OK;

	self->fUpdateVersion = slim_nil;
	self->fUpdateStatus = SLIM_WIDGET_UPDATE_STATUS_NONE;
	self->fUpdateURL = slim_nil;
	self->fBlackListedStatus = SLIM_WIDGETVERIFY_STATUS_NONE;
	self->fFalsifiedStatus = SLIM_WIDGETVERIFY_STATUS_NONE;

	return SLIM_E_OK;

error:
	TWidgetWidgetInfo_Finalize(self);
	return result;
}

static void
TWidgetWidgetInfo_Finalize(TWidgetWidgetInfo *self)
{
	TWidgetWidgetInfo_Abort(self);

	self->fNodeId = slim_nil;

	if (self->fContentId) {
		TString_Delete(self->fContentId);
	}

	if (self->fTitle) {
		TString_Delete(self->fTitle);
	}

	if (self->fVersion) {
		TString_Delete(self->fVersion);
	}

	if (self->fDistributeURL) {
		TURLString_Delete(self->fDistributeURL);
	}

	if (self->fHashHex) {
		TString_Delete(self->fHashHex);
	}

	if (self->fUpdateURL) {
		TURLString_Delete(self->fUpdateURL);
	}

	if (self->fUpdateVersion) {
		TString_Delete(self->fUpdateVersion);
	}

	self->fUpdated = slim_false;
	self->fUpdateStatus = SLIM_WIDGET_UPDATE_STATUS_NONE;
	self->fBlackListedStatus = SLIM_WIDGETVERIFY_STATUS_NONE;
	self->fFalsifiedStatus = SLIM_WIDGETVERIFY_STATUS_NONE;
}

static slim_int
TWidgetWidgetInfo_Progress(TWidgetWidgetInfo *self)
{
	slim_byte *buf;
	slim_byte digest[SLIM_CRYPT_SHS_DIGESTSIZE];
	slim_int result, len;
	slim_bool ok;

	result = SLIM_E_WOULDBLOCK;
	buf = slim_memory_alloc(SLIM_WIDGET_DEFAULT_READ_FILE_CHUNK_SIZE);
	if (!buf) {
		self->fState = SLIM_WIDGET_UPDATE_WIDGET_STATE_DONE;
		self->fErrorCode = SLIM_E_NOMEM;
		return SLIM_E_NOMEM;
	}

	switch (self->fState) {
	case SLIM_WIDGET_UPDATE_WIDGET_STATE_NONE:
		self->fState = SLIM_WIDGET_UPDATE_WIDGET_STATE_OPEN_PACKAGE;
	case SLIM_WIDGET_UPDATE_WIDGET_STATE_OPEN_PACKAGE:
		ok = slimWidgetPackageOpenPeer(self->fStorage, self->fNodeId, &self->fPackageHandle);
		if (!ok) {
			self->fState = SLIM_WIDGET_UPDATE_WIDGET_STATE_DONE;
			self->fErrorCode = SLIM_E_GENERIC;
			result = SLIM_E_GENERIC;
			break;
		}
		ok = TMD_Initialize(&self->fMD, SLIM_CRYPT_MD_ALGO_SHA1);
		if (!ok) {
			slimWidgetPackageClosePeer(self->fStorage, self->fPackageHandle);
			self->fState = SLIM_WIDGET_UPDATE_WIDGET_STATE_DONE;
			self->fErrorCode = SLIM_E_GENERIC;
			result = SLIM_E_GENERIC;
			break;
		}
		TMD_BeginCtx(&self->fMD);
		self->fState = SLIM_WIDGET_UPDATE_WIDGET_STATE_READ_PACKAGE;
		break;
	case SLIM_WIDGET_UPDATE_WIDGET_STATE_READ_PACKAGE:
		len = slimWidgetPackageReadPeer(self->fStorage, self->fPackageHandle, buf, SLIM_WIDGET_DEFAULT_READ_FILE_CHUNK_SIZE);
		SLIM_ASSERT(len <= SLIM_WIDGET_DEFAULT_READ_FILE_CHUNK_SIZE);
		if (len > 0) {
			TMD_UpdateCtx(&self->fMD, buf, len);	
		} else if (len == 0) {
			self->fState = SLIM_WIDGET_UPDATE_WIDGET_STATE_CLOSE_PACKAGE;
		} else {
			slimWidgetPackageClosePeer(self->fStorage, self->fPackageHandle);
			TMD_Finalize(&self->fMD);
			self->fState = SLIM_WIDGET_UPDATE_WIDGET_STATE_DONE;
			self->fErrorCode = SLIM_E_GENERIC;
			result = SLIM_E_GENERIC;
			break;
		}
		break;
	case SLIM_WIDGET_UPDATE_WIDGET_STATE_CLOSE_PACKAGE:
		TMD_EndCtx(&self->fMD, digest);
		TMD_Finalize(&self->fMD);
		slimWidgetPackageClosePeer(self->fStorage, self->fPackageHandle);
		self->fHashHex = String_NewHexLowerSS(digest, SLIM_CRYPT_SHS_DIGESTSIZE);
		if (self->fHashHex == slim_nil) {
			self->fState = SLIM_WIDGET_UPDATE_WIDGET_STATE_DONE;
			self->fErrorCode = SLIM_E_NOMEM;
			result = SLIM_E_NOMEM;
			break;
		}
		self->fState = SLIM_WIDGET_UPDATE_WIDGET_STATE_DONE;
		self->fCalculatedHash = slim_true;
	case SLIM_WIDGET_UPDATE_WIDGET_STATE_DONE:
		result = SLIM_E_OK;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	slim_memory_free(buf);
	return result;
}

static void
TWidgetWidgetInfo_Abort(TWidgetWidgetInfo *self)
{
	switch (self->fState) {
	case SLIM_WIDGET_UPDATE_WIDGET_STATE_NONE:
	case SLIM_WIDGET_UPDATE_WIDGET_STATE_OPEN_PACKAGE:
		break;
	case SLIM_WIDGET_UPDATE_WIDGET_STATE_READ_PACKAGE:
		TMD_Finalize(&self->fMD);
		slimWidgetPackageClosePeer(self->fStorage, self->fPackageHandle);
		break;
	case SLIM_WIDGET_UPDATE_WIDGET_STATE_CLOSE_PACKAGE:
	case SLIM_WIDGET_UPDATE_WIDGET_STATE_DONE:
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	self->fState = SLIM_WIDGET_UPDATE_WIDGET_STATE_DONE;
}


/* TWidgetContentUpdateRetrieverList */

typedef TOpaqueList TWidgetContentUpdateRetrieverList;

#define TWidgetContentUpdateRetrieverList_Initialize TOpaqueList_Initialize
#define TWidgetContentUpdateRetrieverList_Finalize TOpaqueList_Finalize
#define TWidgetContentUpdateRetrieverList_Append(self, item) TOpaqueList_Append(self, (slim_opaque)(item))
#define TWidgetContentUpdateRetrieverList_Remove TOpaqueList_Remove
#define TWidgetContentUpdateRetrieverList_First TOpaqueList_First
#define TWidgetContentUpdateRetrieverList_Next TOpaqueList_Next
#define TWidgetContentUpdateRetrieverList_GetItem(self, pix) ((struct TWidgetContentUpdateRetriever_ *)TOpaqueList_GetItem(self, pix))
#define TWidgetContentUpdateRetrieverList_MakeEmpty TOpaqueList_MakeEmpty


/* TWidgetContentUpdateProcessor */

/* Private methods */
#define TWidgetUpdateProcessor_GetContentUpdateProcessor(IF) ((TWidgetContentUpdateProcessor *)(IF))
static slim_int TWidgetContentUpdateProcessor_PreProgress(TWidgetUpdateProcessor *IF, slim_int *out_sleep);
static void TWidgetContentUpdateProcessor_AbortPreProgress(TWidgetUpdateProcessor *IF);
static void TWidgetContentUpdateProcessor_NotifyRetrieverState(TWidgetUpdateProcessor *IF, slim_int in_state, slim_int in_error, TWidgetUpdateRetriever *in_retriever);

/* Private method called by TWidgetContentUpdateRetriever */
static slim_int TWidgetContentUpdateProcessor_SetUpdateInfo(TWidgetContentUpdateProcessor *self, TWidgetContentResponseWidgetInfo *in_update);

/* miscellaneous stuff */
#ifndef STB_PATCHES_ST20
static void WidgetContentUpdateProcessor_ClearWidgetList(TSpecList *in_list);
#endif /* STB_PATCHES_ST20 */
static slim_int TWidgetContentUpdateProcessor_StartRetrievers(TWidgetContentUpdateProcessor *self);
#define TWidgetContentUpdateProcessor_IsRetrieversFinish(self) ((self)->fNumRetrievers <= (self)->fNumRetrieverSuccess + (self)->fNumRetrieverError + (self)->fNumRetrieverAborted)

/* Private methods */

static void
WidgetContentUpdateProcessor_MakeEmptyWidgetList(TSpecList *in_list)
{
	slim_pix pix;
	TWidgetWidgetInfo *item;

	SLIM_ASSERT(in_list != slim_nil);

	pix = TSpecList_First(in_list);
	while (pix != slim_pix_nil) {
		item = TSpecList_LockItem(in_list, pix);
		TWidgetWidgetInfo_Finalize(item);
		TSpecList_UnlockItem(in_list, pix);
		pix = TSpecList_Next(in_list, pix);
	}

	TSpecList_MakeEmpty(in_list);
}

static slim_int
TWidgetContentUpdateProcessor_StartRetrievers(TWidgetContentUpdateProcessor *self)
{
	TWidgetContentUpdateRetrieverList retrievers;
	slim_bool ok;
	slim_int result;
	slim_pix p, q;
	TWidgetWidgetInfo *w;
	TWidgetContentUpdateRetriever *r;
	slim_bool found;
	slim_bool clean;

	ok = TWidgetContentUpdateRetrieverList_Initialize(&retrievers);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	result = SLIM_E_OK;

	for (p = TSpecList_First(&self->fWidgetInfoList);
		 p != slim_pix_nil;
		 p = TSpecList_Next(&self->fWidgetInfoList, p)) {
		w = TSpecList_LockItem(&self->fWidgetInfoList, p);
		if (!w->fCalculatedHash) {
			TSpecList_UnlockItem(&self->fWidgetInfoList, p);
			continue;
		}

		found = slim_false;
		for (q = TWidgetContentUpdateRetrieverList_First(&retrievers);
			 q != slim_pix_nil;
			 q = TWidgetContentUpdateRetrieverList_Next(&retrievers, q)) {
			r = TWidgetContentUpdateRetrieverList_GetItem(&retrievers, q);
			if (TURLString_EqualUS(w->fDistributeURL, TWidgetContentUpdateRetriever_GetURL(r))) {
				found = slim_true;
				result = TWidgetContentUpdateRetriever_AddWidget(r, w->fTitle, w->fContentId, w->fVersion, w->fHashHex, w->fCheckMethod);
				if (result != SLIM_E_OK) {
					TSpecList_UnlockItem(&self->fWidgetInfoList, p);
					goto error;
				}
			}
			if (found) {
				break;
			}
		}

		if (!found) {
			r = WidgetContentUpdateRetriever_New(self, self->fContext->fBrowser, w->fDistributeURL);
			if (!r) {
				result = SLIM_E_NOMEM;
				TSpecList_UnlockItem(&self->fWidgetInfoList, p);
				goto error;
			}
			result = TWidgetContentUpdateRetriever_AddWidget(r, w->fTitle, w->fContentId, w->fVersion, w->fHashHex, w->fCheckMethod);
			if (result != SLIM_E_OK) {
				SLIM_ASSERT(result == SLIM_E_NOMEM);
				TWidgetUpdateRetriever_Delete(TWidgetContentUpdateRetriever_GetBase(r));
				TSpecList_UnlockItem(&self->fWidgetInfoList, p);
				goto error;
			}
			q = TWidgetContentUpdateRetrieverList_Append(&retrievers, r);
			if (q == slim_pix_nil) {
				TWidgetUpdateRetriever_Delete(TWidgetContentUpdateRetriever_GetBase(r));
				result = SLIM_E_NOMEM;
				TSpecList_UnlockItem(&self->fWidgetInfoList, p);
				goto error;
			}
		}

		TSpecList_UnlockItem(&self->fWidgetInfoList, p);
	}

	clean = slim_false;
	for (q = TWidgetContentUpdateRetrieverList_First(&retrievers);
		 q != slim_pix_nil;
		 q = TWidgetContentUpdateRetrieverList_Next(&retrievers, q)) {
		r = TWidgetContentUpdateRetrieverList_GetItem(&retrievers, q);
		if (clean) {
			TWidgetUpdateRetriever_Delete(TWidgetContentUpdateRetriever_GetBase(r));
		} else {
			p = TWidgetUpdateRetrieverList_Append(&self->fContext->fRetrievers, TWidgetContentUpdateRetriever_GetBase(r));
			if (p == slim_pix_nil) {
				result = SLIM_E_NOMEM;
				TWidgetUpdateRetriever_Delete(TWidgetContentUpdateRetriever_GetBase(r));
				clean = slim_true;
			} else {
				self->fNumRetrievers++;
			}
		}
	}

error:
	TWidgetContentUpdateRetrieverList_MakeEmpty(&retrievers);
	TWidgetContentUpdateRetrieverList_Finalize(&retrievers);

	return result;
}

static slim_int
TWidgetContentUpdateProcessor_PreProgress(TWidgetUpdateProcessor *IF, slim_int *out_sleep)
{
	TWidgetContentUpdateProcessor *self = TWidgetUpdateProcessor_GetContentUpdateProcessor(IF);
	TWidgetWidgetInfo *widget_info;
	slim_int result;
	slim_int poll;
	slim_int sleep;

	if (self->fCurrentPix == slim_pix_nil) {
		self->fCurrentPix = TSpecList_First(&self->fWidgetInfoList);
		SLIM_ASSERT(self->fCurrentPix != slim_pix_nil);
		SLIM_ASSERT(self->fState == SLIM_WIDGETCONTENT_UPDATECHECK_STATE_NONE);
		TBrowser_PostWidgetContentUpdateCheckState(self->fContext->fBrowser, SLIM_WIDGETCONTENT_UPDATECHECK_STATE_SETUP);
		self->fState = SLIM_WIDGETCONTENT_UPDATECHECK_STATE_SETUP;
	}

	widget_info = TSpecList_LockItem(&self->fWidgetInfoList, self->fCurrentPix);
	result = TWidgetWidgetInfo_Progress(widget_info);
	TSpecList_UnlockItem(&self->fWidgetInfoList, self->fCurrentPix);

	switch (result) {
	case SLIM_E_WOULDBLOCK:
		poll = SLIM_POLL_CONTINUE;
		sleep = 0;
		break;
	case SLIM_E_OK:
		self->fNumPreProcessSuccess++;
		self->fCurrentPix = TSpecList_Next(&self->fWidgetInfoList, self->fCurrentPix);
		if (self->fCurrentPix != slim_pix_nil) {
			poll = SLIM_POLL_CONTINUE;
			sleep = 0;
		} else {
			poll = SLIM_POLL_DONE;
			sleep = SLIM_INT_MAX;
		}
		break;
	default:
		if (result == SLIM_E_NOMEM) {
			self->fError = result;
			TBrowser_PostWidgetContentUpdateCheckState(self->fContext->fBrowser, SLIM_WIDGETCONTENT_UPDATECHECK_STATE_DONE);
			self->fState = SLIM_WIDGETCONTENT_UPDATECHECK_STATE_DONE;
			poll = SLIM_POLL_ERROR;
			sleep = SLIM_INT_MAX;
		} else {
			self->fCurrentPix = TSpecList_Next(&self->fWidgetInfoList, self->fCurrentPix);
			if (self->fCurrentPix != slim_pix_nil) {
				poll = SLIM_POLL_CONTINUE;
				sleep = 0;
			} else if (self->fNumPreProcessSuccess > 0) {
				poll = SLIM_POLL_DONE;
				sleep = SLIM_INT_MAX;
			} else {
				self->fError = result;
				TBrowser_PostWidgetContentUpdateCheckState(self->fContext->fBrowser, SLIM_WIDGETCONTENT_UPDATECHECK_STATE_DONE);
				self->fState = SLIM_WIDGETCONTENT_UPDATECHECK_STATE_DONE;
				poll = SLIM_POLL_ERROR;
				sleep = SLIM_INT_MAX;
			}
		}
		break;
	}

	if (poll == SLIM_POLL_DONE) {
		result = TWidgetContentUpdateProcessor_StartRetrievers(self);
		if (result != SLIM_E_OK) {
			SLIM_ASSERT(result == SLIM_E_NOMEM);
			self->fError = result;
			TBrowser_PostWidgetContentUpdateCheckState(self->fContext->fBrowser, SLIM_WIDGETCONTENT_UPDATECHECK_STATE_DONE);
			self->fState = SLIM_WIDGETCONTENT_UPDATECHECK_STATE_DONE;
			poll = SLIM_POLL_ERROR;
			sleep = SLIM_INT_MAX;
		}
	}
	
	*out_sleep = sleep;
	return poll;
}

static void
TWidgetContentUpdateProcessor_AbortPreProgress(TWidgetUpdateProcessor *IF)
{
	TWidgetContentUpdateProcessor *self = TWidgetUpdateProcessor_GetContentUpdateProcessor(IF);
	TWidgetWidgetInfo *widget_info;

	if (self->fCurrentPix != slim_pix_nil) {
		widget_info = TSpecList_LockItem(&self->fWidgetInfoList, self->fCurrentPix);
		TWidgetWidgetInfo_Abort(widget_info);
		TSpecList_UnlockItem(&self->fWidgetInfoList, self->fCurrentPix);
		self->fCurrentPix = slim_pix_nil;
	}
}

static void
TWidgetContentUpdateProcessor_NotifyRetrieverState(TWidgetUpdateProcessor *IF, slim_int in_state, slim_int in_error, TWidgetUpdateRetriever *in_retriever)
{
	TWidgetContentUpdateProcessor *self = TWidgetUpdateProcessor_GetContentUpdateProcessor(IF);

	switch (in_state) {
	case SLIM_UPDATERETRIEVER_STATE_NONE:
		SLIM_ASSERT(slim_false);
		break;
	case SLIM_UPDATERETRIEVER_STATE_PREPROCESSING:
		SLIM_ASSERT(slim_false);
		break;
	case SLIM_UPDATERETRIEVER_STATE_PROCESSING:
		if (self->fState != SLIM_WIDGETCONTENT_UPDATECHECK_STATE_RETRIEVING) {
			SLIM_ASSERT(self->fState == SLIM_WIDGETCONTENT_UPDATECHECK_STATE_SETUP);
			self->fState = SLIM_WIDGETCONTENT_UPDATECHECK_STATE_RETRIEVING;
			TBrowser_PostWidgetContentUpdateCheckState(self->fContext->fBrowser, self->fState);
		}
		break;
	case SLIM_UPDATERETRIEVER_STATE_POSTPROCESSING:
		SLIM_ASSERT(slim_false);
		break;
	case SLIM_UPDATERETRIEVER_STATE_DONE:
		self->fNumRetrieverSuccess++;
		if (TWidgetContentUpdateProcessor_IsRetrieversFinish(self)) {
			self->fState = SLIM_WIDGETCONTENT_UPDATECHECK_STATE_DONE;
			TBrowser_PostWidgetContentUpdateCheckState(self->fContext->fBrowser, self->fState);
		}
		break;
	case SLIM_UPDATERETRIEVER_STATE_ERROR:
		self->fNumRetrieverError++;
		self->fLastRetrieverError = in_error;
		if (TWidgetContentUpdateProcessor_IsRetrieversFinish(self)) {
			self->fState = SLIM_WIDGETCONTENT_UPDATECHECK_STATE_DONE;
			if (self->fNumRetrieverSuccess <= 0) {
				self->fError = self->fLastRetrieverError;
			}
			TBrowser_PostWidgetContentUpdateCheckState(self->fContext->fBrowser, self->fState);
		}
		break;
	case SLIM_UPDATERETRIEVER_STATE_ABORTED:
		self->fNumRetrieverAborted++;
		if (TWidgetContentUpdateProcessor_IsRetrieversFinish(self)) {
			self->fState = SLIM_WIDGETCONTENT_UPDATECHECK_STATE_DONE;
			if (WidgetUpdateRetriever_IsFatal(self->fLastRetrieverError)) {
				/* Abortion after fatal error */
				self->fError = self->fLastRetrieverError;
				TBrowser_PostWidgetContentUpdateCheckState(self->fContext->fBrowser, self->fState);
			}
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

static slim_int
TWidgetContentUpdateProcessor_SetUpdateInfo(TWidgetContentUpdateProcessor *self, TWidgetContentResponseWidgetInfo *in_update)
{
	TWidgetWidgetInfo *widget_info;
	TSpecList *list;
	slim_pix pix;

	SLIM_ASSERT(in_update->fContentId);
	SLIM_ASSERT(in_update->fVersion);

	list = &self->fWidgetInfoList;
	for (pix = TSpecList_First(list); pix != slim_pix_nil; pix = TSpecList_Next(list, pix)) {
		widget_info = TSpecList_LockItem(list, pix);

		if (widget_info->fUpdated || !TString_EqualTS(widget_info->fContentId, in_update->fContentId)) {
			TSpecList_UnlockItem(list, pix);
			continue;
		}

		widget_info->fUpdated = slim_true;
		widget_info->fFalsifiedStatus = in_update->fFalsifiedStatus;
		widget_info->fBlackListedStatus = in_update->fBlackListedStatus;
		widget_info->fUpdateStatus = in_update->fUpdateStatus;
		if (in_update->fUpdateURL) {
			widget_info->fUpdateURL = URLString_NewTS(in_update->fUpdateURL);
			if (!widget_info->fUpdateURL) {
				TSpecList_UnlockItem(list, pix);
				return SLIM_E_NOMEM;
			}
		}
		widget_info->fUpdateVersion = String_NewTS(in_update->fVersion);
		if (!widget_info->fUpdateVersion) {
			if (widget_info->fUpdateURL) {
				TURLString_Delete(widget_info->fUpdateURL);
			}
			TSpecList_UnlockItem(list, pix);
			return SLIM_E_NOMEM;
		}

		TSpecList_UnlockItem(list, pix);
	}

	return SLIM_E_OK;
}

/* Public methods */

TWidgetContentUpdateProcessor *
WidgetContentUpdateProcessor_New(TWidgetUpdateCheckContext *in_context)
{
	TWidgetContentUpdateProcessor *processor;
	slim_bool ok;

	processor = slim_memory_alloc(sizeof(TWidgetContentUpdateProcessor));
	if (!processor) {
		return slim_nil;
	}

	TWidgetUpdateProcessor_Initialize(&processor->fIF);
	processor->fIF.fPreProgress = TWidgetContentUpdateProcessor_PreProgress;
	processor->fIF.fAbortPreProgress = TWidgetContentUpdateProcessor_AbortPreProgress;
	processor->fIF.fNotifyRetrieverState = TWidgetContentUpdateProcessor_NotifyRetrieverState;

	processor->fContext = in_context;

	ok = TSpecList_Initialize(&processor->fWidgetInfoList, sizeof(TWidgetWidgetInfo));
	if (!ok) {
		slim_memory_free(processor);
		return slim_nil;
	}
	processor->fCurrentPix = slim_pix_nil;
	processor->fNumPreProcessSuccess = 0;

	processor->fNumRetrievers = 0;
	processor->fNumRetrieverSuccess = 0;
	processor->fNumRetrieverError = 0;
	processor->fNumRetrieverAborted = 0;
	processor->fLastRetrieverError = SLIM_E_OK;

	processor->fState = SLIM_WIDGETCONTENT_UPDATECHECK_STATE_NONE;
	processor->fError = SLIM_E_OK;

	return processor;
}

void
TWidgetContentUpdateProcessor_Delete(TWidgetContentUpdateProcessor *self)
{
	WidgetContentUpdateProcessor_MakeEmptyWidgetList(&self->fWidgetInfoList);
	TSpecList_Finalize(&self->fWidgetInfoList);
	slim_memory_free(self);
}

slim_int
TWidgetContentUpdateProcessor_AddWidget(TWidgetContentUpdateProcessor *self, slim_opaque in_node_id, TWidgetContentInfo *in_info, slim_int in_method)
{
	slim_int result;
	TWidgetWidgetInfo widget_info;
	slim_pix pix;

	result = TWidgetWidgetInfo_Initialize(&widget_info, self->fContext->fBrowser, self->fContext->fStorage, 
										  in_node_id, in_info, in_method);
	if (result != SLIM_E_OK) {
		return result;
	}

	pix = TSpecList_Append(&self->fWidgetInfoList, &widget_info);
	if (pix == slim_pix_nil) {
		TWidgetWidgetInfo_Finalize(&widget_info);
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

void
TWidgetContentUpdateProcessor_RemoveWidget(TWidgetContentUpdateProcessor *self, slim_opaque in_node_id)
{
	slim_pix cur, nxt;
	TWidgetWidgetInfo *widget_info;

	cur = TSpecList_First(&self->fWidgetInfoList);
	while (cur != slim_pix_nil) {
		nxt = TSpecList_Next(&self->fWidgetInfoList, cur);

		widget_info = TSpecList_LockItem(&self->fWidgetInfoList, cur);
		if (widget_info->fNodeId == in_node_id) {
			TWidgetWidgetInfo_Finalize(widget_info);
			TSpecList_UnlockItem(&self->fWidgetInfoList, cur);
			TSpecList_Remove(&self->fWidgetInfoList, cur);
			break;
		}
		TSpecList_UnlockItem(&self->fWidgetInfoList, cur);

		cur = nxt;
	}
}

slim_int
TWidgetContentUpdateProcessor_GetNumWidgets(TWidgetContentUpdateProcessor *self)
{
	return TSpecList_Length(&self->fWidgetInfoList);
}

slim_int
TWidgetContentUpdateProcessor_GetUpdateCheckState(TWidgetContentUpdateProcessor *self)
{
	return self->fState;
}

slim_int
TWidgetContentUpdateProcessor_GetErrorCode(TWidgetContentUpdateProcessor *self)
{
	return self->fError;
}

slim_bool
TWidgetContentUpdateProcessor_GetUpdateInfo(TWidgetContentUpdateProcessor *self, slim_opaque in_node_id, TWidgetContentUpdateInfo *out_info)
{
	TWidgetWidgetInfo *widget_info;
	TSpecList *list;
	slim_pix pix;

	if (self->fState != SLIM_WIDGETCONTENT_UPDATECHECK_STATE_DONE) {
		return slim_false;
	}

	list = &self->fWidgetInfoList;
	for (pix = TSpecList_First(list); pix != slim_pix_nil; pix = TSpecList_Next(list, pix)) {
		widget_info = TSpecList_LockItem(list, pix);

		if (widget_info->fUpdated && widget_info->fNodeId == in_node_id) {
			if (out_info) {
				out_info->fUpdateURI = widget_info->fUpdateURL;
				out_info->fUpdateStatus = widget_info->fUpdateStatus;
				out_info->fBlackListedStatus = widget_info->fBlackListedStatus;
				out_info->fFalsifiedStatus = widget_info->fFalsifiedStatus;
			}
			TSpecList_UnlockItem(list, pix);
			return slim_true;
		}

		TSpecList_UnlockItem(list, pix);
	}

	return slim_false;
}


/* TWidgetContentUpdateRetriever */

#define SLIM_WIDGET_UPDATE_XML_DECLARATION SLIM_T("<?xml version=\"1.0\" encoding=\"utf-8\"?>")
#define SLIM_WIDGET_UPDATE_XMLNS SLIM_T("http://widgets.access-company.com/2.0/w/")
#define SLIM_WIDGET_UPDATE_REQUEST_HEADER SLIM_T("Content-Type: application/xml; charset=utf-8\015\012")

struct TWidgetContentUpdateRequestItem_ {
	TString fTitle;
	TString fId;
	TString fVersion;
	TString fHashHex;
	slim_int fMethod;
};
typedef struct TWidgetContentUpdateRequestItem_ TWidgetContentUpdateRequestItem;

static void
TWidgetContentUpdateRequestItem_Initialize(TWidgetContentUpdateRequestItem *self, TString in_title, TString in_id, TString in_version, TString in_hash, slim_int in_method)
{
	self->fTitle = in_title;
	self->fId = in_id;
	self->fVersion = in_version;
	self->fHashHex = in_hash;
	self->fMethod = in_method;
}

/* Private methods */
#define TWidgetUpdateRetriever_GetContentUpdateRetriever(base) ((TWidgetContentUpdateRetriever *)(base))
static void TWidgetContentUpdateRetriever_Delete(TWidgetUpdateRetriever *base);
static slim_int TWidgetContentUpdateRetriever_InitializeContentRequest(TWidgetUpdateRetriever *base, TContentRequest *out_req);
static slim_int TWidgetContentUpdateRetriever_ParseResponse(TWidgetUpdateRetriever *base, slim_char *in_response, slim_int in_len, slim_bool in_eof);

static void
TWidgetContentUpdateRetriever_Delete(TWidgetUpdateRetriever *base)
{
	TWidgetContentUpdateRetriever *self = TWidgetUpdateRetriever_GetContentUpdateRetriever(base);

	TSpecList_Finalize(&self->fWidgetInfoList);
	TWContentResXMLParser_Finalize(&self->fParser);
	WContentResXMLParser_Finalize(&self->fParserClass);
	TWidgetUpdateRetriever_Finalize(&self->fBase);
	slim_memory_free(self);
}

#ifdef CHKERR
#undef CHKERR
#endif
#define CHKERR(expr) { if (!(expr)) return slim_false; }

static slim_bool
WidgetContentUpdateRetriever_FormatCheckmethod(TString inout_str, TStringFormatCookie *inout_cookie, slim_int in_method)
{
	slim_bool first;

	CHKERR(TString_FormatCS(inout_str, inout_cookie, SLIM_T("<checkMethod")));
	CHKERR(TString_FormatCS(inout_str, inout_cookie, SLIM_T(" type=\"")));
	first = slim_true;
	if (in_method & SLIM_WIDGETCONTENT_UPDATECHECK_METHOD_UPDATE) {
		CHKERR(TString_FormatCS(inout_str, inout_cookie, SLIM_T("update")));
		first = slim_false;
	}
	if (in_method & SLIM_WIDGETCONTENT_UPDATECHECK_METHOD_BLACKLIST) {
		if (!first) {
			CHKERR(TString_FormatCS(inout_str, inout_cookie, SLIM_T(",")));
		}
		CHKERR(TString_FormatCS(inout_str, inout_cookie, SLIM_T("blacklist")));
		first = slim_false;
	}
	if (in_method & SLIM_WIDGETCONTENT_UPDATECHECK_METHOD_FALSIFICATION) {
		if (!first) {
			CHKERR(TString_FormatCS(inout_str, inout_cookie, SLIM_T(",")));
		}
		CHKERR(TString_FormatCS(inout_str, inout_cookie, SLIM_T("falsification")));
		first = slim_false;
	}
	CHKERR(TString_FormatCS(inout_str, inout_cookie, SLIM_T("\"")));
	CHKERR(TString_FormatCS(inout_str, inout_cookie, SLIM_T("/>")));
	
	return slim_true;
}

#ifdef CHKERR
#undef CHKERR
#endif
#define CHKERR(expr) { if (!(expr)) { TSpecList_UnlockItem(in_list, pix); return slim_false; } }

static slim_bool
WidgetContentUpdateRetriever_FormatWidgetInfoList(TString inout_str, TStringFormatCookie *inout_cookie, TSpecList *in_list)
{
	TWidgetContentUpdateRequestItem *widget_info;
	slim_pix pix;

	for (pix = TSpecList_First(in_list); pix != slim_pix_nil; pix = TSpecList_Next(in_list, pix)) {
		widget_info = TSpecList_LockItem(in_list, pix);

		CHKERR(TString_FormatCS(inout_str, inout_cookie, SLIM_T("<widget title=\"")));
		CHKERR(TString_FormatTS(inout_str, inout_cookie, widget_info->fTitle));
		CHKERR(TString_FormatCS(inout_str, inout_cookie, SLIM_T("\" id=\"")));
		CHKERR(TString_FormatTS(inout_str, inout_cookie, widget_info->fId));
		CHKERR(TString_FormatCS(inout_str, inout_cookie, SLIM_T("\" version=\"")));
		CHKERR(TString_FormatTS(inout_str, inout_cookie, widget_info->fVersion));
		CHKERR(TString_FormatCS(inout_str, inout_cookie, SLIM_T("\" hash=\"")));
		CHKERR(TString_FormatTS(inout_str, inout_cookie, widget_info->fHashHex));
		CHKERR(TString_FormatCS(inout_str, inout_cookie, SLIM_T("\">")));
		CHKERR(WidgetContentUpdateRetriever_FormatCheckmethod(inout_str, inout_cookie, widget_info->fMethod));
		CHKERR(TString_FormatCS(inout_str, inout_cookie, SLIM_T("</widget>")));

		TSpecList_UnlockItem(in_list, pix);
	}

	return slim_true;
}

#ifdef CHKERR
#undef CHKERR
#endif
#define CHKERR(expr) { if (!(expr)) goto end_string_format; }

static TString
WidgetContentUpdateRetriever_WidgetRequestXML(TSpecList *in_list)
{
	TStringFormatCookie cookie;
	TString str;

	str = String_NewCS(SLIM_T(""));
	if (!str) {
		return slim_nil;
	}

	TString_StartFormat(str, &cookie);
	CHKERR(TString_FormatCS(str, &cookie, SLIM_WIDGET_UPDATE_XML_DECLARATION));
	CHKERR(TString_FormatCS(str, &cookie, SLIM_T("<nfw xmlns=\"")));
	CHKERR(TString_FormatCS(str, &cookie, SLIM_WIDGET_UPDATE_XMLNS));
	CHKERR(TString_FormatCS(str, &cookie, SLIM_T("\">")));
	CHKERR(WidgetContentUpdateRetriever_FormatWidgetInfoList(str, &cookie, in_list));
	CHKERR(TString_FormatCS(str, &cookie, SLIM_T("</nfw>")));
	TString_EndFormat(str, &cookie);

	return str;

end_string_format:
	TString_EndFormat(str, &cookie);
	TString_Delete(str);
	return slim_nil;
}

static slim_int
TWidgetContentUpdateRetriever_InitializeContentRequest(TWidgetUpdateRetriever *base, TContentRequest *out_req)
{
	TWidgetContentUpdateRetriever *self = TWidgetUpdateRetriever_GetContentUpdateRetriever(base);
	TBrowser *browser;
	slim_int result;
	TURLString uri;
	TString postdata;
	slim_bool ok;

	browser = TWidgetContentUpdateRetriever_GetBase(self)->fBrowser;

	result = slim_www_make_html_url_nocdata(slim_nil, TURLString_Lock(self->fURL), TURLString_Length(self->fURL),
											SLIM_CHARSET_US_ASCII, SLIM_CHARSET_US_ASCII, &browser->fURLSchemeInfoClass, 
											&uri, slim_nil);
	TURLString_Unlock(self->fURL);
	if (result != SLIM_E_OK) {
		return result;
	}

	result = TContentRequest_I18NInitializeUS(out_req, &browser->fContentClass, SLIM_CONTENT_BY_USER, 
											  SLIM_CONTENT_METHOD_POST, slim_nil, uri, SLIM_CHARSET_US_ASCII, 
											  slim_nil);
	TURLString_Delete(uri);
	if (result != SLIM_E_OK) {
		return result;
	}

	postdata = WidgetContentUpdateRetriever_WidgetRequestXML(&self->fWidgetInfoList);
	if (postdata == slim_nil) {
		TContentRequest_Finalize(out_req);
		return SLIM_E_NOMEM;
	}
	ok = TContentRequest_SetPostDataSS(out_req, SLIM_CONTENT_POST_PLAINTEXT,
									   TString_Lock(postdata), TString_Length(postdata));
	TString_Unlock(postdata);
	TString_Delete(postdata);
	if (!ok) {
		TContentRequest_Finalize(out_req);
		return SLIM_E_NOMEM;
	}

	/* Specify the Content-Type */
	out_req->fHTTPHeader = String_NewCS(SLIM_WIDGET_UPDATE_REQUEST_HEADER);
	if (!out_req->fHTTPHeader) {
		TContentRequest_Finalize(out_req);
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_int
TWidgetContentUpdateRetriever_ParseResponse(TWidgetUpdateRetriever *base, slim_char *in_response, slim_int in_len, slim_bool in_eof)
{
	TWidgetContentUpdateRetriever *self = TWidgetUpdateRetriever_GetContentUpdateRetriever(base);
	TWidgetContentUpdateProcessor *processor = TWidgetUpdateProcessor_GetContentUpdateProcessor(base->fProcessor);
	slim_int result;
	slim_vhandle list;
	TWidgetContentResponseWidgetInfo *update;
	slim_int len;
	slim_int i;

	result = TWContentResXMLParser_Parse(&self->fParser, in_response, in_len, in_eof);
	if (result != SLIM_E_OK) {
		return result;
	}

	list = self->fParser.fResponseInfo.fWidgetInfoList;
	len = self->fParser.fResponseInfo.fWidgetInfoLen;
	if (!list) {
		return result;
	}

	update = slim_vhandle_lock(list);
	for (i = 0; i < len; i++) {
		result = TWidgetContentUpdateProcessor_SetUpdateInfo(processor, &update[i]);
		if (result != SLIM_E_OK) {
			SLIM_ASSERT(result == SLIM_E_NOMEM);
			break;
		}
	}
	slim_vhandle_unlock(list);

	return result;
}

TWidgetContentUpdateRetriever *
WidgetContentUpdateRetriever_New(TWidgetContentUpdateProcessor *in_processor, TBrowser *in_browser, TURLString in_url)
{
	TWidgetContentUpdateRetriever *retriever;
	slim_bool ok;

	retriever = slim_memory_alloc(sizeof(TWidgetContentUpdateRetriever));
	if (!retriever) {
		return slim_nil;
	}

	TWidgetUpdateRetriever_Initialize(&retriever->fBase, in_browser, TWidgetContentUpdateProcessor_GetIF(in_processor));
	retriever->fBase.fDelete = TWidgetContentUpdateRetriever_Delete;
	retriever->fBase.fInitializeContentRequest = TWidgetContentUpdateRetriever_InitializeContentRequest;
	retriever->fBase.fParseResponse = TWidgetContentUpdateRetriever_ParseResponse;

	WContentResXMLParser_Initialize(&retriever->fParserClass);
	ok = TWContentResXMLParser_Initialize(&retriever->fParser, &retriever->fParserClass);
	if (!ok) {
		goto error1;
	}

	retriever->fURL = in_url;

	ok = TSpecList_Initialize(&retriever->fWidgetInfoList, sizeof(TWidgetContentUpdateRequestItem));
	if (!ok) {
		goto error2;
	}

	return retriever;

error2:
	TWContentResXMLParser_Finalize(&retriever->fParser);
error1:
	WContentResXMLParser_Finalize(&retriever->fParserClass);
	TWidgetUpdateRetriever_Finalize(&retriever->fBase);
	slim_memory_free(retriever);

	return slim_nil;
}

slim_int
TWidgetContentUpdateRetriever_AddWidget(TWidgetContentUpdateRetriever *self, TString in_title, TString in_id, TString in_version, TString in_hash, slim_int in_method)
{
	TWidgetContentUpdateRequestItem item;
	slim_pix pix;

	TWidgetContentUpdateRequestItem_Initialize(&item, in_title, in_id, in_version, in_hash, in_method);

	pix = TSpecList_Append(&self->fWidgetInfoList, &item);
	if (pix == slim_pix_nil) {
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}
#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */
