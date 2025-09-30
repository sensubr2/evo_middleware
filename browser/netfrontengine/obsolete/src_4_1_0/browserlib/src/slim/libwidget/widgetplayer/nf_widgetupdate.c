/*
	nf_widgetupdate.c
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  nf_widgetupdate.c
 */

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
#include <slim/private/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/widgetupdate.h>

/* TWidgetUpdateCheckContext */

slim_bool
TWidgetUpdateCheckContext_Initialize(TWidgetUpdateCheckContext *self, TBrowser *in_browser, slim_opaque in_storage, slim_opaque in_user_data)
{
	slim_bool ok;

	slim_memset(self, 0, sizeof(TWidgetUpdateCheckContext));

	self->fBrowser = in_browser;
	self->fStorage = in_storage;
	self->fUserData = in_user_data;

	ok = TWidgetUpdateProcessorList_Initialize(&self->fPreProcessors);
	if (!ok) {
		return slim_false;
	}

	ok = TWidgetUpdateRetrieverList_Initialize(&self->fRetrievers);
	if (!ok) {
		TWidgetUpdateProcessorList_Finalize(&self->fPreProcessors);
		return slim_false;
	}

	ok = TWidgetUpdateProcessorList_Initialize(&self->fPostProcessors);
	if (!ok) {
		TWidgetUpdateRetrieverList_Finalize(&self->fRetrievers);
		TWidgetUpdateProcessorList_Finalize(&self->fPreProcessors);
		return slim_false;
	}

	return slim_true;
}

void
TWidgetUpdateCheckContext_Finalize(TWidgetUpdateCheckContext *self)
{
	TWidgetUpdateProcessorList_MakeEmpty(&self->fPreProcessors);
	TWidgetUpdateProcessorList_Finalize(&self->fPreProcessors);

	TWidgetUpdateRetrieverList_MakeEmpty(&self->fRetrievers);
	TWidgetUpdateRetrieverList_Finalize(&self->fRetrievers);

	TWidgetUpdateProcessorList_MakeEmpty(&self->fPostProcessors);
	TWidgetUpdateProcessorList_Finalize(&self->fPostProcessors);
}


/* TWidgetUpdateProcessor */

/* TWidgetUpdateProcessor default methods. */
static slim_int TWidgetUpdateProcessor_DefaultProgress(TWidgetUpdateProcessor *self, slim_int *out_sleep){ return SLIM_POLL_DONE; }
static void TWidgetUpdateProcessor_DefaultAbortProgress(TWidgetUpdateProcessor *self){}
static void TWidgetUpdateProcessor_DefaultNotifyRetrieverState(TWidgetUpdateProcessor *self, slim_int in_state, slim_int in_error, TWidgetUpdateRetriever *in_retriever){}

void
TWidgetUpdateProcessor_Initialize(TWidgetUpdateProcessor *self)
{
	self->fPreProgress = TWidgetUpdateProcessor_DefaultProgress;
	self->fPostProgress = TWidgetUpdateProcessor_DefaultProgress;
	self->fAbortPreProgress = TWidgetUpdateProcessor_DefaultAbortProgress;
	self->fAbortPostProgress = TWidgetUpdateProcessor_DefaultAbortProgress;
	self->fNotifyRetrieverState = TWidgetUpdateProcessor_DefaultNotifyRetrieverState;
}


/* TWidgetUpdateRetriever */

static slim_int
Content_WidgetUpdate_Open(TContentClass *in_class, TContentRequest *in_req, TContent *out_cont)
{
	TContentSpec spec;
	slim_int err;
	TContent cont;

	TContentRequest_SetCacheMode(in_req, SLIM_CONTENT_INHIBIT_WRITE_CACHE|SLIM_CONTENT_CACHE_NOCACHE);

	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_TCONTENT);
	cont = Content_New(in_class, in_req);
	SLIM_FROM_POP();
	if (cont == slim_nil)
		return SLIM_E_NOMEM;

	spec = Content_NewContentSpec(in_class, in_req);
	if (spec == slim_nil) {
		TContent_Close(cont);
		return SLIM_E_NOMEM;
	}
	TContentSpec_SetChannelState(spec, SLIM_CONTENTSTATE_OPEN);
	err = TContentSpec_AllocChannel(spec, in_req->fSchemeID);
	if (err != SLIM_E_OK) {
		TContentSpec_Tidy(spec, slim_true);
		TContentSpec_Delete0(spec);
		TContent_Close(cont);
		return err;
	}

	TContent_SetContentSpec(cont, spec);
	*out_cont = cont;
	return SLIM_E_OK;
}

static void
TContent_WidgetUpdate_Close(TContent self)
{
	iTContent *iself;

	iself = TContent_Lock(self);

	if(iself->fContentSpec) {
		TContentSpec_AbortAll(iself->fContentSpec);
		TContentSpec_Tidy(iself->fContentSpec, slim_false);
		TContentSpec_Delete0(iself->fContentSpec);
		iself->fContentSpec = slim_nil;
	}
	if(iself->fReferer)
		TURLString_Delete(iself->fReferer);
	if (iself->fFragment)
		TString_Delete(iself->fFragment);

	if(iself->fUsageContext)
		TDRMUsageContext_Delete(iself->fUsageContext);
	if(iself->fMediaObject)
		TDRMMediaObject_Delete(iself->fMediaObject);
	if(iself->fMultiContent)
		TMultiContent_Close(iself->fMultiContent);
	TContent_Unlock(self);
	TContent_Delete0(self);
}

static slim_bool
HTTPStream_WidgetUpdate_SetRedirectPageUserPass(THTTPStreamClass *in_class, slim_int in_target, 
												TURLString in_orig_url, TURLString in_url)
{
	THTTPAuthInfo auth_info;
	THTTPAuthNode *auth_node;
	slim_split_ss challenge_ss, realm_ss;
	slim_pix auth_info_pix, auth_node_pix;
	slim_bool keep_user, keep_pass, ok;
	slim_char *challenge, *realm;
	slim_int type;

	ok = slim_true;
	auth_info_pix = HTTPStream_FindAuthInfoPix(in_class, in_target, in_orig_url, slim_nil, -1, slim_nil, &auth_node_pix);
	if (auth_info_pix != slim_pix_nil) {
		SLIM_ASSERT(auth_node_pix != slim_pix_nil);
		THTTPAuthCache_GetInfo(&in_class->fAuthCache, auth_info_pix, &auth_info);

		auth_node = (THTTPAuthNode *)TTree_LockItem(&in_class->fAuthCache.fBase, auth_node_pix);
		type = auth_node->fType;
		TTree_UnlockItem(&in_class->fAuthCache.fBase, auth_node_pix);

		keep_user = auth_info.fFlag & SLIM_HTTP_AUTH_INFO_KEEP_USER;
		keep_pass = auth_info.fFlag & SLIM_HTTP_AUTH_INFO_KEEP_PASS;

		if (auth_info.fChallenge != slim_nil) {
			challenge = TString_Lock(auth_info.fChallenge);
			SLIM_SPLIT_SS_SET(challenge_ss, challenge, slim_strlen(challenge));
		} else {
			SLIM_ASSERT(type == SLIM_HTTP_AUTH_TYPE_BASIC);
			SLIM_SPLIT_SS_SET(challenge_ss, SLIM_T(""), 0); /* dummy */
		}

		if (auth_info.fRealm != slim_nil) {
			realm = TString_Lock(auth_info.fRealm);
			SLIM_SPLIT_SS_SET(realm_ss, realm, slim_strlen(realm));
		} else {
			SLIM_ASSERT(slim_false);
			SLIM_SPLIT_SS_SET(realm_ss, SLIM_T(""), 0); /* dummy */
		}

		ok = HTTPStream_SetUserPassX(in_class, type, in_target, &challenge_ss, &realm_ss, auth_info.fUser,
									 auth_info.fPass, in_url, slim_nil, -1, keep_user, keep_pass);

		if (auth_info.fRealm != slim_nil) {
			TString_Unlock(auth_info.fRealm);
		}
		if (auth_info.fChallenge != slim_nil) {
			TString_Unlock(auth_info.fChallenge);
		}
	}

	return ok;
}

static slim_bool
TContent_WidgetUpdate_ReOpen(TContent self)
{
	/* Like TContentSpec_ReOpen() without manipulation of TContentSpecList. */

	TContentSpec spec;
	iTContentSpec *ispec;
	TContentCoreSpec core_spec;
	TURLString new_url = slim_nil;
	slim_int err, flag, core_spec_flag;
	slim_bool set_auth, ok;
	THTTPChannelClass *channel_class;

	spec = TContent_ContentSpec(self);

	if (!TContentSpec_IsReopen(spec)) {
		return slim_false;
	}

	ispec = TContentSpec_Lock(spec);

	ispec->fExtFlag &= ~SLIM_CNTSPEC_EXT_REOPEN;

	/* clear redirect infomation, and redirect to new location		*/
	/* clear unnecessary data and preserve necessary one. 			*/
	/* see TContentSpec_Tidy(). general, request data is necessary,	*/
	/* com data is reset by TContentSpec_FreeChannel().				*/
	/* response data should be reset.								*/

	if (ispec->fRedirectURL) {
		/* Ugh!:
			TContentSpec::fRedirectURL may include a fragment.
			TContentSpec::fURL must not include a fragment.
			it is necessary to replace TContent::fFragment to new fragment.
		*/
		SLIM_FROM_PUSH(SLIM_CONTENT_FROM_TCONTENTSPEC);
		err = TURLString_MakeURLWithoutFragment(ispec->fRedirectURL, ispec->fClass->fURLSchemeInfoClass, &new_url);
		SLIM_FROM_POP();
		TURLString_Delete(ispec->fRedirectURL);
		ispec->fRedirectURL = slim_nil;
		if (err != SLIM_E_OK) {
			goto error;
		}
	}

	if (new_url != slim_nil) {
		if (ispec->fOriginalURL == slim_nil)
			ispec->fOriginalURL = ispec->fURL; /* move */
		else
			TURLString_Delete(ispec->fURL);	/* delete */
		/* redirect is done by original method */
		ispec->fURL = new_url;
	}

	/* flag maintenance, clear content related flags */
	flag = ispec->fFlag & ~(SLIM_POLL_DONEBIT | SLIM_CONTENT_TYPEAVAIL | SLIM_CONTENT_CONTENTAVAIL);								
 	core_spec_flag = TContentCoreSpec_Flag(ispec->fCoreSpec) & ~(SLIM_CORESPEC_FLAG_HISTORY_ONLY | SLIM_CORESPEC_FLAG_MEMORY_ONLY);

	/* com */
	if (ispec->fContentChannel) {
		(*ispec->fContentChannelClass->fDeleteProc)(ispec->fContentChannel, spec);
		ispec->fContentChannel = slim_nil;
	}

	core_spec = ContentCoreSpec_New();
	if (core_spec == slim_nil) {
		err = SLIM_E_NOMEM;
		goto error;
	}

	TContentCoreSpec_SetFlag(core_spec, core_spec_flag, slim_true);
	TContentSpec_ChangeCoreSpec(spec, core_spec);

	ispec->fFlag = flag;

	/* alloc channel */
	err = TContentSpec_AllocChannel(spec, SLIM_URL_SCHEME_UNKNOWN);
	if (err != SLIM_E_OK) {
		goto error;
	}

	set_auth = slim_true;
	if (TURLString_EqualUS(ispec->fOriginalURL, ispec->fURL)) {
		TURLString_Delete(ispec->fOriginalURL);
		ispec->fOriginalURL = slim_nil;
		set_auth = slim_false;
	}

	if (!set_auth) {
		goto exit;
	}

	/* widget update use http channel */
	channel_class = (THTTPChannelClass *)ispec->fContentChannelClass;

	SLIM_ASSERT(ispec->fOriginalURL != slim_nil);
	ok = HTTPStream_WidgetUpdate_SetRedirectPageUserPass(&channel_class->fStreamClass,
						SLIM_HTTP_AUTH_TARGET_PAGE, ispec->fOriginalURL, ispec->fURL);
	if (!ok) {
		err = SLIM_E_NOMEM;
		goto error;
	}

exit:
	TContentSpec_Unlock(spec);
	return slim_true;
error:
	TContentSpec_Unlock(spec);
	TContentSpec_SetErrorCode(spec, err);
	return slim_false;
}

enum {
	UPDATERETRIEVER_CONTINUE = 1,
	UPDATERETRIEVER_BREAK
};

static slim_bool
WidgetUpdateRetriever_ServerCertConfirmCallback(TSSL in_ssl, slim_int in_verify_result, TCertList in_list, slim_opaque in_aux)
{
	TWidgetUpdateRetriever *self = (TWidgetUpdateRetriever *)in_aux;

	self->fSSLCertVerify.fSSL = in_ssl;
	self->fSSLCertVerify.fFailed = slim_true;

	return slim_true;
}

static slim_int
TWidgetUpdateRetriever_StateNone(TWidgetUpdateRetriever *self, slim_int *out_poll, slim_int *out_sleep)
{
	SLIM_ASSERT(self->fState == SLIM_UPDATERETRIEVER_STATE_NONE);

	self->fState = SLIM_UPDATERETRIEVER_STATE_PREPROCESSING;
	self->f1stTime = slim_true;

	return UPDATERETRIEVER_CONTINUE;
}

static slim_int
TWidgetUpdateRetriever_StatePreProcessing(TWidgetUpdateRetriever *self, slim_int *out_poll, slim_int *out_sleep)
{
	slim_int poll, sleep, error;

	SLIM_ASSERT(self->fState == SLIM_UPDATERETRIEVER_STATE_PREPROCESSING);

	if (!self->fPreProgress) {
		self->fState = SLIM_UPDATERETRIEVER_STATE_PROCESSING;
		self->f1stTime = slim_true;
		return UPDATERETRIEVER_CONTINUE;
	}

	if (self->f1stTime) {
		TWidgetUpdateProcessor_NotifyRetrieverState(self->fProcessor, self->fState, SLIM_E_OK, self);
		self->f1stTime = slim_false;
	}

	poll = (*(self->fPreProgress))(self, &sleep, &error);
	if (poll == SLIM_POLL_CONTINUE) {
		*out_poll = poll;
		*out_sleep = sleep;
		return UPDATERETRIEVER_BREAK;
	}
	if (poll == SLIM_POLL_DONE) {
		self->fState = SLIM_UPDATERETRIEVER_STATE_PROCESSING;
		self->f1stTime = slim_true;
		return UPDATERETRIEVER_CONTINUE;
	} else {
		SLIM_ASSERT(poll == SLIM_POLL_ERROR);
		self->fState = SLIM_UPDATERETRIEVER_STATE_ERROR;
		TWidgetUpdateProcessor_NotifyRetrieverState(self->fProcessor, self->fState, error, self);
		self->f1stTime = slim_true;
		*out_poll = WidgetUpdateRetriever_IsFatal(error) ? SLIM_POLL_ERROR : SLIM_POLL_DONE;
		*out_sleep = SLIM_INT_MAX;
		return UPDATERETRIEVER_BREAK;
	}
}

static slim_int
TWidgetUpdateRetriever_StateProcessing(TWidgetUpdateRetriever *self, slim_int *out_poll, slim_int *out_sleep)
{
	slim_int sleep;
	slim_int result, poll, error;
	TSSLServerCertConfirmProc backup_proc;
	slim_opaque backup_aux;
	slim_int channel_state;
	slim_bool complete;
	slim_vhandle content;
	slim_char *s;

	SLIM_ASSERT(self->fState == SLIM_UPDATERETRIEVER_STATE_PROCESSING);

	if (self->f1stTime) {
		if (!self->fInitializeContentRequest) {
			self->fState = SLIM_UPDATERETRIEVER_STATE_DONE;
			self->f1stTime = slim_true;
			TWidgetUpdateProcessor_NotifyRetrieverState(self->fProcessor, self->fState, SLIM_E_OK, self);
			*out_poll = SLIM_POLL_DONE;
			*out_sleep = SLIM_INT_MAX;
			return UPDATERETRIEVER_BREAK;
		} else {
			TContentRequest req;

			TWidgetUpdateProcessor_NotifyRetrieverState(self->fProcessor, self->fState, SLIM_E_OK, self);
			result = (*(self->fInitializeContentRequest))(self, &req);
			if (result == SLIM_E_OK) {
				result = Content_WidgetUpdate_Open(&self->fBrowser->fContentClass, &req, &self->fContent);
				TContentRequest_Finalize(&req);
			}
			if (result != SLIM_E_OK) {
				self->fState = SLIM_UPDATERETRIEVER_STATE_ERROR;
				self->f1stTime = slim_true;
				TWidgetUpdateProcessor_NotifyRetrieverState(self->fProcessor, self->fState, result, self);
				*out_poll = WidgetUpdateRetriever_IsFatal(result) ? SLIM_POLL_ERROR : SLIM_POLL_DONE;
				*out_sleep = SLIM_INT_MAX;
				return UPDATERETRIEVER_BREAK;
			}
			self->f1stTime = slim_false;
		}
	}

	/* The seme trick as in TAppLogManager_DataSend() [nf_applog_http.c] */
	backup_proc = TBrowser_HTTPStreamClass(self->fBrowser)->fSSLConfirmProc;
	backup_aux = TBrowser_HTTPStreamClass(self->fBrowser)->fSSLConfirmAux;
	HTTPStream_SetSSLServerCertConfirmProc(TBrowser_HTTPStreamClass(self->fBrowser), WidgetUpdateRetriever_ServerCertConfirmCallback, (slim_opaque)self);

	if (self->fSSLCertVerify.fFailed) {
		self->fSSLCertVerify.fFailed = slim_false;
		TSSL_ServerCertConfirm(self->fSSLCertVerify.fSSL, SLIM_CERT_E_VERIFY, slim_false);
		self->fSSLCertVerify.fSSL = slim_nil;
	}

	poll = TContent_Progress(self->fContent, &sleep);

	HTTPStream_SetSSLServerCertConfirmProc(TBrowser_HTTPStreamClass(self->fBrowser), backup_proc, backup_aux);

	if (SLIM_POLL_FLAG(poll) == SLIM_POLL_ERROR) {
		self->fState = SLIM_UPDATERETRIEVER_STATE_ERROR;
		self->f1stTime = slim_true;
		error = TContent_ErrorCode(self->fContent);
		TWidgetUpdateProcessor_NotifyRetrieverState(self->fProcessor, self->fState, error, self);
		*out_poll = WidgetUpdateRetriever_IsFatal(error) ? SLIM_POLL_ERROR : SLIM_POLL_DONE;
		*out_sleep = SLIM_INT_MAX;
		return UPDATERETRIEVER_BREAK;
	} else if (SLIM_POLL_FLAG(poll) == SLIM_POLL_BREAK) {
		if (!TContent_WidgetUpdate_ReOpen(self->fContent)) {
			TContent_Abort(self->fContent);
			self->fState = SLIM_UPDATERETRIEVER_STATE_ERROR;
			self->f1stTime = slim_true;
			error = TContent_ErrorCode(self->fContent);
			SLIM_ASSERT(error == SLIM_E_NOMEM);
			TWidgetUpdateProcessor_NotifyRetrieverState(self->fProcessor, self->fState, error, self);
			*out_poll = WidgetUpdateRetriever_IsFatal(error) ? SLIM_POLL_ERROR : SLIM_POLL_DONE;
			*out_sleep = SLIM_INT_MAX;
			return UPDATERETRIEVER_BREAK;
		} else {
			*out_poll = SLIM_POLL_CONTINUE;
			*out_sleep = 0;
			return UPDATERETRIEVER_BREAK;
		}
	}

	channel_state = TContent_ChannelState(self->fContent);
	if (channel_state != SLIM_CONTENTSTATE_TRANSFERRING && channel_state != SLIM_CONTENTSTATE_TRANSFERRED) {
		*out_poll = SLIM_POLL_CONTINUE;
		*out_sleep = 0;
		return UPDATERETRIEVER_BREAK;
	}

	complete = TContent_IsComplete(self->fContent);
	if (self->fParseResponse && TContent_StatusCode(self->fContent) == SLIM_HTTP_CODE_OK) {
		content = TContent_Content(self->fContent);
		if (content != slim_nil) {
			s = slim_vhandle_lock(content);
			result = (*(self->fParseResponse))(self, s, TContent_CurrentLength(self->fContent), complete);
			slim_vhandle_unlock(content);
			if (result != SLIM_E_OK && result != SLIM_E_WOULDBLOCK) {
				self->fState = SLIM_UPDATERETRIEVER_STATE_ERROR;
				self->f1stTime = slim_true;
				TWidgetUpdateProcessor_NotifyRetrieverState(self->fProcessor, self->fState, result, self);
				*out_poll = WidgetUpdateRetriever_IsFatal(result) ? SLIM_POLL_ERROR : SLIM_POLL_DONE;
				*out_sleep = SLIM_INT_MAX;
				return UPDATERETRIEVER_BREAK;
			}
		}
	}
	if (!complete) {
		*out_poll = SLIM_POLL_CONTINUE;
		*out_sleep = 0;
		return UPDATERETRIEVER_BREAK;
	} else if (TContent_StatusCode(self->fContent) == SLIM_HTTP_CODE_OK) {
		self->fState = SLIM_UPDATERETRIEVER_STATE_POSTPROCESSING;
		self->f1stTime = slim_true;
		return UPDATERETRIEVER_CONTINUE;
	} else {
		self->fState = SLIM_UPDATERETRIEVER_STATE_ERROR;
		self->f1stTime = slim_true;
		TWidgetUpdateProcessor_NotifyRetrieverState(self->fProcessor, self->fState, SLIM_E_GENERIC, self);
		*out_poll = SLIM_POLL_DONE;
		*out_sleep = SLIM_INT_MAX;
		return UPDATERETRIEVER_BREAK;
	}
}

static void
TWidgetUpdateRetriever_StatePostProcessing(TWidgetUpdateRetriever *self, slim_int *out_poll, slim_int *out_sleep)
{
	slim_int poll, sleep, error;

	SLIM_ASSERT(self->fState == SLIM_UPDATERETRIEVER_STATE_POSTPROCESSING);

	if (!self->fPostProgress) {
		self->fState = SLIM_UPDATERETRIEVER_STATE_DONE;
		TWidgetUpdateProcessor_NotifyRetrieverState(self->fProcessor, self->fState, SLIM_E_OK, self);
		self->f1stTime = slim_true;
		*out_poll = SLIM_POLL_DONE;
		*out_sleep = SLIM_INT_MAX;
		return;
	}

	if (self->f1stTime) {
		TWidgetUpdateProcessor_NotifyRetrieverState(self->fProcessor, self->fState, SLIM_E_OK, self);
		self->f1stTime = slim_false;
	}

	poll = (*(self->fPostProgress))(self, &sleep, &error);
	if (poll == SLIM_POLL_CONTINUE) {
		*out_poll = poll;
		*out_sleep = sleep;
	} else if (poll == SLIM_POLL_DONE) {
		self->fState = SLIM_UPDATERETRIEVER_STATE_DONE;
		TWidgetUpdateProcessor_NotifyRetrieverState(self->fProcessor, self->fState, SLIM_E_OK, self);
		self->f1stTime = slim_true;
		*out_poll = SLIM_POLL_DONE;
		*out_sleep = SLIM_INT_MAX;
	} else {
		SLIM_ASSERT(poll == SLIM_POLL_ERROR);
		self->fState = SLIM_UPDATERETRIEVER_STATE_ERROR;
		TWidgetUpdateProcessor_NotifyRetrieverState(self->fProcessor, self->fState, error, self);
		self->f1stTime = slim_true;
		*out_poll = WidgetUpdateRetriever_IsFatal(error) ? SLIM_POLL_ERROR : SLIM_POLL_DONE;
		*out_sleep = SLIM_INT_MAX;
	}
}


void
TWidgetUpdateRetriever_Initialize(TWidgetUpdateRetriever *self, TBrowser *in_browser, TWidgetUpdateProcessor *in_processor)
{
	slim_memset(self, 0, sizeof(TWidgetUpdateRetriever));

	self->fBrowser = in_browser;
	self->fProcessor = in_processor;
	self->fContent = slim_nil;
	self->fState = SLIM_UPDATERETRIEVER_STATE_NONE;
	self->f1stTime = slim_true;
	self->fSSLCertVerify.fSSL = slim_nil;
	self->fSSLCertVerify.fFailed = slim_false;
}

void
TWidgetUpdateRetriever_Finalize(TWidgetUpdateRetriever *self)
{
	if (self->fContent) {
		TContent_WidgetUpdate_Close(self->fContent);
		self->fContent = slim_nil;
	}
}

slim_int
TWidgetUpdateRetriever_Progress(TWidgetUpdateRetriever *self, slim_int *out_sleep)
{
	slim_int poll;
	slim_int sleep;

	switch (self->fState) {
	case SLIM_UPDATERETRIEVER_STATE_NONE:
		if (TWidgetUpdateRetriever_StateNone(self, &poll, &sleep) == UPDATERETRIEVER_BREAK) {
			break;
		}
	case SLIM_UPDATERETRIEVER_STATE_PREPROCESSING:
		if (TWidgetUpdateRetriever_StatePreProcessing(self, &poll, &sleep) == UPDATERETRIEVER_BREAK) {
			break;
		}
	case SLIM_UPDATERETRIEVER_STATE_PROCESSING:
		if (TWidgetUpdateRetriever_StateProcessing(self, &poll, &sleep) == UPDATERETRIEVER_BREAK) {
			break;
		}
	case SLIM_UPDATERETRIEVER_STATE_POSTPROCESSING:
		TWidgetUpdateRetriever_StatePostProcessing(self, &poll, &sleep);
		break;
	case SLIM_UPDATERETRIEVER_STATE_DONE:
	case SLIM_UPDATERETRIEVER_STATE_ERROR:
	case SLIM_UPDATERETRIEVER_STATE_ABORTED:
	default:
		SLIM_ASSERT(slim_false);
		sleep = SLIM_INT_MAX;
		poll = SLIM_POLL_DONE;
		break;
	}

	*out_sleep = sleep;
	return poll;
}

slim_bool
TWidgetUpdateRetriever_Abort(TWidgetUpdateRetriever *self, TWidgetUpdateProcessor *in_processor)
{
	if (self->fProcessor != in_processor) {
		return slim_false;
	}

	switch (self->fState) {
	case SLIM_UPDATERETRIEVER_STATE_NONE:
		break;
	case SLIM_UPDATERETRIEVER_STATE_PREPROCESSING:
		if (self->fAbortPreProcess) {
			(*(self->fAbortPreProcess))(self);
		}
		break;
	case SLIM_UPDATERETRIEVER_STATE_PROCESSING:
		TContent_Abort(self->fContent);
		break;
	case SLIM_UPDATERETRIEVER_STATE_POSTPROCESSING:
		if (self->fAbortPostProcess) {
			(*(self->fAbortPostProcess))(self);
		}
		break;
	case SLIM_UPDATERETRIEVER_STATE_DONE:
	case SLIM_UPDATERETRIEVER_STATE_ERROR:
	case SLIM_UPDATERETRIEVER_STATE_ABORTED:
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	self->fState = SLIM_UPDATERETRIEVER_STATE_ABORTED;
	TWidgetUpdateProcessor_NotifyRetrieverState(self->fProcessor, self->fState, SLIM_E_OK, self);
	self->f1stTime = slim_true;
	return slim_true;
}
#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */
