/*
	widgetdownloader.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/libinet.h>
#include <slim/ssl/ssl.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wmnet_glue.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/jamdownloaderlib_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/appjam_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/widgetdownloader.h>
#include <slim/widget/widgetmanager/libwidgetmgr/wm.h>
#include <slim/widget/widgetmanager/libwidgetmgr/wm_peer_security.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

enum {
	SLIM_JAM_MIDP_DOWNLOADER_OPEN,
	SLIM_JAM_MIDP_DOWNLOADER_DOWNLOAD,
	SLIM_JAM_MIDP_DOWNLOADER_HEADER_DOWNLOADED,
	SLIM_JAM_MIDP_DOWNLOADER_DOWNLOADED,
	SLIM_JAM_MIDP_DOWNLOADER_FINISH,

	/* Added for Widget Downloader*/
	SLIM_JAM_MIDP_DOWNLOADER_SSL_CONFIRM
};
#define WIDGET_DOWNLOAD_REDIRECTION_MAX_TIME 5
static slim_int
widgetdownloader_convert_wmstore_type(slim_int in_wm_store_type)
{
	slim_int ret;

	ret = SLIM_CERT_STORE_TYPE_NONE;
	switch (in_wm_store_type) {
	case WIDGETMGR_SECURITY_STORE_TYPE_ROM:
		ret = SLIM_CERT_STORE_TYPE_ROM;
		break;
	case WIDGETMGR_SECURITY_STORE_TYPE_MEM:
		ret = SLIM_CERT_STORE_TYPE_MEM;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	return ret;
}

static slim_int
widgetdownloader_convert_wmcert_type(slim_int in_wm_cert_type)
{
	slim_int ret;

	ret = SLIM_CERT_TYPE_NONE;
	switch (in_wm_cert_type) {
	case WIDGETMGR_SECURITY_CERT_TYPE_ROOT:
		ret = SLIM_CERT_TYPE_ROOT;
		break;
	case WIDGETMGR_SECURITY_CERT_TYPE_CA:
		ret = SLIM_CERT_TYPE_CA;
		break;
	case WIDGETMGR_SECURITY_CERT_TYPE_SERVER:
		ret = SLIM_CERT_TYPE_SERVER;
		break;
	case WIDGETMGR_SECURITY_CERT_TYPE_CLIENT:
		ret = SLIM_CERT_TYPE_CLIENT;
		break;
	case WIDGETMGR_SECURITY_CERT_TYPE_CRL:
		ret = SLIM_CERT_TYPE_CRL;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	return ret;
}

static slim_int
TWidgetDownloader_ImportCertificate(TWidgetDownloader self, TSSLClass *in_ssl)
{
	TWMCertListImportInfo wmcert;
	TCertListImportInfo cert;
	TCertList certlist;
	slim_int cert_num;
	slim_int ret;
	slim_int i;

	ret = SSL_OpenCertDB(in_ssl, &certlist);
	if (ret != SLIM_E_OK) {
		return ret;
	}

	cert_num = widgetmgrGetSSLCertPeer(slim_nil, 0);
	for (i = 0; i < cert_num; i++) {
		slim_memset(&wmcert, 0, sizeof(TWMCertListImportInfo));
		ret = widgetmgrGetSSLCertPeer(&wmcert, i);
		if (ret) {
			return SLIM_E_GENERIC;
		}

		cert.fStoreType = widgetdownloader_convert_wmstore_type(wmcert.fStoreType);
		cert.fCertType = widgetdownloader_convert_wmcert_type(wmcert.fCertType);
		cert.fRecFlag = SLIM_CDBREC_FLAG_TRUST_FOR_ALL;
		cert.fName = wmcert.fName;
		cert.fDERCert = wmcert.fDERCert;
		cert.fDERCertLen = wmcert.fDERCertLen;
		cert.fDERPrKey = slim_nil;
		cert.fDERPrKeyLen = 0;

		ret = TCertList_ImportCert(certlist, &cert, slim_true);
		widgetmgrFreeSSLCertPeer(&wmcert, i);
		if (ret <  0) {
			SSL_CloseCertDB(in_ssl, certlist);
			return ret;
		}
	}

	SSL_CloseCertDB(in_ssl, certlist);

	return SLIM_E_OK;
}

static slim_bool
WidgetDownloader_CustomInitialize(void *fCustomAux, struct iWMNetCIOContext *self)
{
	TWidgetDownloader dl = (TWidgetDownloader)fCustomAux;
	iTWidgetDownloader *idl;
	slim_int ret;
	slim_bool ret_custom;

	ret = TWidgetDownloader_ImportCertificate(dl, self->fSSLClass);
	if (ret != SLIM_E_OK) {
		goto error_exit;
	}

	idl = TWidgetDownloader_Lock(dl);
	if (idl->fCustomInitializeProc) {
		ret_custom = (*idl->fCustomInitializeProc)(dl, self->fChannelClass, self->fSSLClass, self->fContentClass, idl->fCustomAux);
		if (!ret_custom) {
			TWidgetDownloader_Unlock(dl);
			goto error_exit;
		}
	}
	TWidgetDownloader_Unlock(dl);

	return slim_true;
error_exit:
	return slim_false;
}

static void
WidgetDownloader_CustomFinalize(void *fCustomAux, struct iWMNetCIOContext *self)
{
	TWidgetDownloader dl = (TWidgetDownloader)fCustomAux;
	iTWidgetDownloader *idl;

	idl = TWidgetDownloader_Lock(dl);
	if (idl->fCustomFinalizeProc) {
		(*idl->fCustomFinalizeProc)(dl, self->fChannelClass, self->fSSLClass, self->fContentClass, idl->fCustomAux);
	}
	TWidgetDownloader_Unlock(dl);
}

static void
TWidgetDownloader_DownloadNotify(slim_opaque in_notify_aux, slim_int in_download_id, slim_int in_result, slim_int in_status_code)
{
	TWidgetDownloader self;
	iTWidgetDownloader *iself;
	iTJamDownloaderLib *ijamdl;
	slim_int result;

	self = (TWidgetDownloader)in_notify_aux;
	SLIM_ASSERT(self);
	iself = TWidgetDownloader_Lock(self);

	ijamdl = TJamDownloaderLib_Lock(iself->fJamdl);

	switch (in_result) {
	case WMNET_RESULT_OK_HEADER:
		ijamdl->fState = SLIM_JAM_MIDP_DOWNLOADER_HEADER_DOWNLOADED;
		result = WIDGET_DOWNLOADER_NOTIFY_RESULT_OK_HEADER;
		ijamdl->fStatusCode = in_status_code;
		break;
	case WMNET_RESULT_OK_CONTENT:
		ijamdl->fState = SLIM_JAM_MIDP_DOWNLOADER_DOWNLOADED;
		result = WIDGET_DOWNLOADER_NOTIFY_RESULT_OK_CONTENT;
		break;
	case WMNET_RESULT_CLOSED:
		/* Check if stream closed before receiving content */
		if (ijamdl->fState != SLIM_JAM_MIDP_DOWNLOADER_DOWNLOADED && ijamdl->fResult == 0) {
			result = WIDGET_DOWNLOADER_NOTIFY_RESULT_DISCONNECTED_WITHOUT_CONTENT;
		} else {
			result = WIDGET_DOWNLOADER_NOTIFY_RESULT_CLOSED;
		}
		break;
	case WMNET_RESULT_SSL_HANDSHAKING:
	case WMNET_RESULT_SSL_CLIENT_AUTHENTICATING:
		/* do not notify */
		goto exit;
		break;
	case WMNET_RESULT_ERROR:
	case WMNET_RESULT_WHOLE_TIMEOUT:
	case WMNET_RESULT_AUTH_UNKNOWN:
	case WMNET_RESULT_AUTH_INCORRECT:
	/* if a user select "no" at SSL confirmation dialog */
	case WMNET_RESULT_SSL_TERMINATED:
	/* other SSL errors */
	case WMNET_RESULT_SSL_ERROR:
	case WMNET_RESULT_SSL_MT_COMPETITION:
	case WMNET_RESULT_SIZE_OVER:
	case WMNET_RESULT_REQUEST_TIMEOUT:
	case WMNET_RESULT_BLOCKED:
	/* TWMNet_GetCert() is not available at this result */
	default:
		result = WIDGET_DOWNLOADER_NOTIFY_RESULT_ERROR;
		break;
	}

	ijamdl->fResult = in_result;

	if (iself->fNotifyProc) {
		(*iself->fNotifyProc)(iself->fNotifyAux, result, in_result);
	}

exit:
	TJamDownloaderLib_Unlock(iself->fJamdl);
	TWidgetDownloader_Unlock(self);
}

void
TWidgetDownloader_ReplyHttpsConfirm(TWidgetDownloader self, slim_bool in_ret)
{
	iTWidgetDownloader *iself;
	iTJamDownloaderLib *ijamdl;

	iself = TWidgetDownloader_Lock(self);

	ijamdl = TJamDownloaderLib_Lock(iself->fJamdl);
	SLIM_ASSERT(ijamdl->fState == SLIM_JAM_MIDP_DOWNLOADER_SSL_CONFIRM);
	ijamdl->fState = SLIM_JAM_MIDP_DOWNLOADER_DOWNLOAD;
	TJamDownloaderLib_Unlock(iself->fJamdl);

	if (iself->fHttpsReplyProc) {
		(*iself->fHttpsReplyProc)(iself->fHttpsReplyArg, iself->fHttpsReplyType, in_ret);
	}

	iself->fHttpsReplyProc = slim_nil;
	iself->fHttpsReplyArg = 0;
	iself->fHttpsReplyType = 0;

	TWidgetDownloader_Unlock(self);

}

static slim_bool
WidgetDownloader_HttpsConfirmProc(slim_opaque in_confirm_aux, WMNet_HttpsReplyProc in_reply, slim_int in_reply_arg, slim_int in_type)
{
	TWidgetDownloader self;
	iTWidgetDownloader *iself;
	iTJamDownloaderLib *ijamdl;
	slim_int ret_confirm;
	slim_bool ret;

	self = (TWidgetDownloader)in_confirm_aux;

	iself = TWidgetDownloader_Lock(self);

#if 0
	switch (in_type) {
	case JAM_DOWNLOADER_HTTPS_CONFIRM_SESSION_FAILED:
	case JAM_DOWNLOADER_HTTPS_CONFIRM_VERIFY_ERROR:
	case JAM_DOWNLOADER_HTTPS_CONFIRM_CERT_INVALID:
	case JAM_DOWNLOADER_HTTPS_CONFIRM_NOISSUER:
	case JAM_DOWNLOADER_HTTPS_CONFIRM_INVALID_CN:
	case JAM_DOWNLOADER_HTTPS_CONFIRM_ROOT_EXPIRED:
	case JAM_DOWNLOADER_HTTPS_CONFIRM_EXPIRED:
	default:
		break;
	}
#endif

	ret = slim_false;
	if (iself->fConfirmProc) {
		ret_confirm = (*iself->fConfirmProc)(iself->fConfirmAux, in_type);
		ret = (ret_confirm == SLIM_E_OK)? slim_true: slim_false;
	}

	if (ret) {
		iself->fHttpsReplyProc = in_reply;
		iself->fHttpsReplyArg = in_reply_arg;
		iself->fHttpsReplyType = in_type;

		ijamdl = TJamDownloaderLib_Lock(iself->fJamdl);
		SLIM_ASSERT(ijamdl->fState == SLIM_JAM_MIDP_DOWNLOADER_DOWNLOAD);
		ijamdl->fState = SLIM_JAM_MIDP_DOWNLOADER_SSL_CONFIRM;
		TJamDownloaderLib_Unlock(iself->fJamdl);
	}

	TWidgetDownloader_Unlock(self);

	return ret;
}

static slim_bool
WidgetDownloader_RedirectConfirmProc(slim_opaque in_confirm_aux, WMNet_RedirectReplyProc in_reply, slim_int in_reply_arg, slim_int in_status_code)
{
	if (in_reply) {
		(*in_reply)(in_reply_arg);
	}
	return slim_true;
}

/* APIs */
TWidgetDownloader
WidgetDownloader_New(TWidgetDownloaderCustomizeInfo *info)
{
	TWidgetDownloader self;
	iTWidgetDownloader *iself;
	iTJamDownloaderLib *ijamdl;
	iWMNetCIOContext context;

	self = (TWidgetDownloader)slim_handle_alloc(sizeof(iTWidgetDownloader));
	if (self == slim_nil) {
		return slim_nil;
	}

	iself = TWidgetDownloader_Lock(self);
	slim_memset(iself, 0, sizeof(iTWidgetDownloader));
	iself->fUserData = slim_nil;
	iself->fNotifyProc = slim_nil;
	iself->fNotifyAux = slim_nil;
	iself->fConfirmProc = slim_nil;
	iself->fConfirmAux = slim_nil;

	iself->fJamdl = (TJamDownloaderLib)appjam_handle_alloc(sizeof(iTJamDownloaderLib));
	if (iself->fJamdl == slim_nil) {
		goto bailout_0;
	}
	iself->fCustomInitializeProc = info->fCustomInitializeProc;
	iself->fCustomFinalizeProc = info->fCustomFinalizeProc;
	iself->fCustomAux = info->fCustomAux;

	slim_memset(&context, 0, sizeof(iWMNetCIOContext));
	/* set custoize function */
	context.fCustomInitializeProc = WidgetDownloader_CustomInitialize;
	context.fCustomFinalizeProc = WidgetDownloader_CustomFinalize;
	context.fCustomAux = self;

	ijamdl = TJamDownloaderLib_Lock(iself->fJamdl);
	slim_memset(ijamdl, 0, sizeof(iTJamDownloaderLib));
	ijamdl->fUrl = slim_nil;
	ijamdl->fState = SLIM_JAM_MIDP_DOWNLOADER_OPEN;
	ijamdl->fStatusCode = -1;
	ijamdl->fResult = 0;
	ijamdl->fWMNetClass = TWMNetClass_New(&context);

	if(ijamdl->fWMNetClass == slim_nil){
		goto bailout_1;
	}
	TJamDownloaderLib_Unlock(iself->fJamdl);
	TWidgetDownloader_Unlock(self);
	return self;

bailout_1:
	TJamDownloaderLib_Unlock(iself->fJamdl);
	appjam_handle_free((slim_handle)iself->fJamdl);
bailout_0:
	TWidgetDownloader_Unlock(self);

	slim_handle_free((slim_handle)self);
	return slim_nil;
}

void
TWidgetDownloader_Delete(TWidgetDownloader self)
{
	iTWidgetDownloader *iself;
	iself = TWidgetDownloader_Lock(self);

	TJamDownloaderLib_Delete(iself->fJamdl);

	TWidgetDownloader_Unlock(self);
	slim_handle_free((slim_handle)self);
}

slim_int
TWidgetDownloader_Prepare(TWidgetDownloader self, TWidgetDownloaderParam *in_param)
{
	iTWidgetDownloader *iself;
	iTJamDownloaderLib *ijamdl;
	slim_int ret = SLIM_E_GENERIC;
	TWMNetOption jamopt;

	iself = TWidgetDownloader_Lock(self);

	ret = TJamDownloaderLib_SetURL(iself->fJamdl, in_param->fDownloadURL, in_param->fDownloadURLLen);
	if (ret != SLIM_E_OK) {
		return ret;
	}

	jamopt.proxy_host = in_param->fProxyHost;
	jamopt.proxy_host_len = in_param->fProxyHostLen;
	jamopt.proxy_http_port = in_param->fProxyHttpPort;
	jamopt.proxy_https_port = in_param->fProxyHttpsPort;
	jamopt.http_timeout = 0; /* this value is ignored. */
	jamopt.proxy_user = in_param->fProxyUser;
	jamopt.proxy_user_len = in_param->fProxyUserLen;
	jamopt.proxy_pass = in_param->fProxyPass;
	jamopt.proxy_pass_len = in_param->fProxyPassLen;
	jamopt.prim_dns = in_param->fPrimaryDns;
	jamopt.prim_dns_len = in_param->fPrimaryDnsLen;
	jamopt.second_dns = in_param->fSecondDns;
	jamopt.second_dns_len = in_param->fSecondDnsLen;

	jamopt.session.fURL = in_param->fSession.fURL;
	jamopt.session.fURLLen = in_param->fSession.fURLLen;
	jamopt.session.fSSLSession = in_param->fSession.fSSLSession;
	jamopt.session.fSSLSessionLen = in_param->fSession.fSSLSessionLen;
	jamopt.session.fAuthTarget = in_param->fSession.fAuthTarget;
	jamopt.session.fAuthType = in_param->fSession.fAuthType;
	jamopt.session.fUser = in_param->fSession.fUser;
	jamopt.session.fUserLen = in_param->fSession.fUserLen;
	jamopt.session.fPass = in_param->fSession.fPass;
	jamopt.session.fPassLen = in_param->fSession.fPassLen;
	jamopt.session.fRealm = in_param->fSession.fRealm;
	jamopt.session.fRealmLen = in_param->fSession.fRealmLen;
	jamopt.session.fChallenge = in_param->fSession.fChallenge;
	jamopt.session.fChallengeLen = in_param->fSession.fChallengeLen;
	jamopt.session.fNonce = in_param->fSession.fNonce;
	jamopt.session.fNonceLen = in_param->fSession.fNonceLen;

	ijamdl = TJamDownloaderLib_Lock(iself->fJamdl);

	ret = TWMNetClass_SetOption(ijamdl->fWMNetClass, &jamopt);
	if (ret != WMNET_RETVAL_OK) {
		return SLIM_E_GENERIC;
	}
	TWMNetClass_SetTimeout(ijamdl->fWMNetClass, in_param->fHttpConnectTimeout, in_param->fHttpRequestTimeout, in_param->fHttpResponseTimeout);
	TJamDownloaderLib_Unlock(iself->fJamdl);

	TWidgetDownloader_Unlock(self);
	return ret;
}

slim_int
TWidgetDownloader_Download(TWidgetDownloader self, slim_int *out_sleep)
{
	slim_int result = 0;
	iTWidgetDownloader *iself;
	iTJamDownloaderLib *ijamdl;

	SLIM_ASSERT(self);

	iself = TWidgetDownloader_Lock(self);
	ijamdl = TJamDownloaderLib_Lock(iself->fJamdl);

	switch (ijamdl->fState) {
	case SLIM_JAM_MIDP_DOWNLOADER_OPEN:
		ijamdl->fWMNet = TWMNet_Open(ijamdl->fWMNetClass, ijamdl->fUrl, ijamdl->fUrlLen, WMNET_OP_JAR);
		TWMNet_Connect(ijamdl->fWMNet, TWidgetDownloader_DownloadNotify, (slim_opaque)self, 
						WidgetDownloader_HttpsConfirmProc, (slim_opaque)self, 
						WidgetDownloader_RedirectConfirmProc, (slim_opaque)self);
		ijamdl->fState = SLIM_JAM_MIDP_DOWNLOADER_DOWNLOAD;
		result = SLIM_E_WOULDBLOCK;
		*out_sleep = 0;
		TJamDownloaderLib_EnableRedirect(iself->fJamdl, slim_true);
		TJamDownloaderLib_SetMaxRedirect(iself->fJamdl, WIDGET_DOWNLOAD_REDIRECTION_MAX_TIME);
		TJamDownloaderLib_DenyRelativeRedirect(iself->fJamdl, slim_true);
		break;
	case SLIM_JAM_MIDP_DOWNLOADER_DOWNLOAD:
	case SLIM_JAM_MIDP_DOWNLOADER_SSL_CONFIRM:
	case SLIM_JAM_MIDP_DOWNLOADER_HEADER_DOWNLOADED:
		*out_sleep = TWMNetClass_Progress(ijamdl->fWMNetClass);
		result = SLIM_E_WOULDBLOCK;
		if (ijamdl->fState == SLIM_JAM_MIDP_DOWNLOADER_DOWNLOADED)
			*out_sleep = 0;
		break;
	case SLIM_JAM_MIDP_DOWNLOADER_DOWNLOADED:
		ijamdl->fState = SLIM_JAM_MIDP_DOWNLOADER_FINISH;
		result = SLIM_E_OK;
		*out_sleep = -1;
		break;
	case SLIM_JAM_MIDP_DOWNLOADER_FINISH:
		/* FALLTHROUGH */
	default:
		result = SLIM_WM_E_ILLEGAL_STATE;
		*out_sleep = -1;
		break;
	}

	TJamDownloaderLib_Unlock(iself->fJamdl);
	TWidgetDownloader_Unlock(self);
	return result;
}

slim_opaque
TWidgetDownloader_UserData(TWidgetDownloader self)
{
	iTWidgetDownloader *iself;
	slim_opaque ret;

	iself = TWidgetDownloader_Lock(self);
	ret = iself->fUserData;
	TWidgetDownloader_Unlock(self);

	return ret;
}

void
TWidgetDownloader_SetUserData(TWidgetDownloader self, slim_opaque in_use_data)
{
	iTWidgetDownloader *iself;

	iself = TWidgetDownloader_Lock(self);
	iself->fUserData = in_use_data;
	TWidgetDownloader_Unlock(self);
}

slim_int
TWidgetDownloader_SetUserAgent(TWidgetDownloader self, slim_char *in_agent, slim_int in_len)
{
	iTWidgetDownloader *iself;
	iTJamDownloaderLib *ijdl;
	slim_int ret;

	iself = TWidgetDownloader_Lock(self);
	SLIM_ASSERT(iself->fJamdl != slim_nil);

	ijdl = TJamDownloaderLib_Lock(iself->fJamdl);
	ret = TWMNetClass_SetUserAgent(ijdl->fWMNetClass, in_agent, in_len);
	if (ret != WMNET_RETVAL_OK) {
		ret = SLIM_E_GENERIC;
	}
	TJamDownloaderLib_Unlock(iself->fJamdl);
	TWidgetDownloader_Unlock(self);

	return ret;
}

void
TWidgetDownloader_SetNotifyStateProc(TWidgetDownloader self, WidgetDownloader_NotifyStateProc in_notify_proc, slim_opaque in_aux_data)
{
	iTWidgetDownloader *iself;

	iself = TWidgetDownloader_Lock(self);
	iself->fNotifyProc = in_notify_proc;
	iself->fNotifyAux = in_aux_data;
	TWidgetDownloader_Unlock(self);
}

void
TWidgetDownloader_SetNotifySSLConfirmProc(TWidgetDownloader self, WidgetDownloader_NotifySSLConfirmProc in_confirm_proc, slim_opaque in_aux_data)
{
	iTWidgetDownloader *iself;

	iself = TWidgetDownloader_Lock(self);
	iself->fConfirmProc = in_confirm_proc;
	iself->fConfirmAux = in_aux_data;
	TWidgetDownloader_Unlock(self);
}

slim_int
TWidgetDownloader_ContentType(TWidgetDownloader self, slim_char *out_type, slim_int in_len)
{
	iTWidgetDownloader *iself;
	slim_int ret;

	iself = TWidgetDownloader_Lock(self);
	ret = TJamDownloaderLib_GetContentType(iself->fJamdl, out_type, in_len);
	TWidgetDownloader_Unlock(self);

	return ret;
}

slim_int
TWidgetDownloader_ContentLength(TWidgetDownloader self)
{
	iTWidgetDownloader *iself;
	slim_int ret;

	iself = TWidgetDownloader_Lock(self);
	ret = TJamDownloaderLib_GetContentLength(iself->fJamdl);
	TWidgetDownloader_Unlock(self);

	return ret;
}

slim_int
TWidgetDownloader_DownloadedSize(TWidgetDownloader self)
{
	iTWidgetDownloader *iself;
	slim_int ret;

	iself = TWidgetDownloader_Lock(self);
	ret = TJamDownloaderLib_DownloadedSize(iself->fJamdl);
	TWidgetDownloader_Unlock(self);

	return ret;
}

slim_int
TWidgetDownloader_DownloadedContent(TWidgetDownloader self, slim_byte *out_buf, slim_int in_buf_len)
{
	iTWidgetDownloader *iself;
	slim_int ret;

	iself = TWidgetDownloader_Lock(self);
	ret = TJamDownloaderLib_DownloadedContent(iself->fJamdl, out_buf, in_buf_len);
	TWidgetDownloader_Unlock(self);

	return ret;
}

void
TWidgetDownloader_AbortDownload(TWidgetDownloader self)
{
	iTWidgetDownloader *iself;

	iself = TWidgetDownloader_Lock(self);
	TJamDownloaderLib_AbortDownload(iself->fJamdl);
	TWidgetDownloader_Unlock(self);
}

slim_int
TWidgetDownloader_GetStatusCode(TWidgetDownloader self)
{
	iTWidgetDownloader *iself;
	slim_int ret;

	iself = TWidgetDownloader_Lock(self);
	ret =  TJamDownloaderLib_GetStatusCode(iself->fJamdl);
	TWidgetDownloader_Unlock(self);

	return ret;
}

slim_int
TWidgetDownloader_GetOriginalStatusCode(TWidgetDownloader self)
{
	iTWidgetDownloader *iself;
	slim_int ret;

	iself = TWidgetDownloader_Lock(self);
	ret =  TJamDownloaderLib_GetOriginalStatusCode(iself->fJamdl);
	TWidgetDownloader_Unlock(self);

	return ret;
}

slim_int
TWidgetDownloader_GetURL(TWidgetDownloader self, slim_char *out_url, slim_int in_len)
{
	iTWidgetDownloader *iself;
	slim_int ret;

	iself = TWidgetDownloader_Lock(self);
	ret =  TJamDownloaderLib_GetURL(iself->fJamdl, out_url, in_len);
	TWidgetDownloader_Unlock(self);

	return ret;
}

void
TWidgetDownloader_SetDNSServer(TWidgetDownloader self, slim_ip_addr *in_prim, slim_ip_addr *in_sec)
{
	iTWidgetDownloader *iself;
	iTJamDownloaderLib *ijdl;

	SLIM_ASSERT(self != slim_nil);
	iself = TWidgetDownloader_Lock(self);
	SLIM_ASSERT(iself->fJamdl != slim_nil);
	ijdl = TJamDownloaderLib_Lock(iself->fJamdl);

	TWMNetClass_SetDNSServer(ijdl->fWMNetClass, in_prim, in_sec);
	TJamDownloaderLib_Unlock(iself->fJamdl);
	TWidgetDownloader_Unlock(self);
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */
