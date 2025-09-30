/*
	widgetdownloader.h
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/private/widget/widgetmanager/libwidgetmgr/jamdownloaderlib.h>
#include <slim/libcore.h>
#include <slim/libinet.h>

#ifndef WIDGETDOWNLOADER_H
#define WIDGETDOWNLOADER_H

SLIM_BEGIN_C_LINKAGE


typedef struct iTWidgetDownloader_ iTWidgetDownloader;
typedef struct iTWidgetDownloader_ **TWidgetDownloader;

enum {
	WIDGET_DOWNLOADER_NOTIFY_RESULT_OK_HEADER = 0,
	WIDGET_DOWNLOADER_NOTIFY_RESULT_OK_CONTENT,
	WIDGET_DOWNLOADER_NOTIFY_RESULT_DISCONNECTED_WITHOUT_CONTENT,
	WIDGET_DOWNLOADER_NOTIFY_RESULT_CLOSED,
	WIDGET_DOWNLOADER_NOTIFY_RESULT_ERROR,

	WIDGET_DOWNLOADER_NOTIFY_CONFIRM_SSL, 
	WIDGET_DOWNLOADER_NOTIFYS
};

typedef void (*WidgetDownloader_NotifyStateProc)(slim_opaque aux, slim_int ret, slim_int ret_detail);
typedef slim_int (*WidgetDownloader_NotifySSLConfirmProc)(slim_opaque in_aux, slim_int in_type);

struct iTWidgetDownloader_ {
	TJamDownloaderLib fJamdl;
	slim_opaque fUserData;
	WidgetDownloader_NotifyStateProc fNotifyProc;
	slim_opaque fNotifyAux;
	WidgetDownloader_NotifySSLConfirmProc fConfirmProc;
	slim_opaque fConfirmAux;
	slim_bool (*fCustomInitializeProc)(TWidgetDownloader self, THTTPChannelClass *in_channel, TSSLClass *in_ssl, TContentClass *in_content, slim_opaque in_auxdata);
	void (*fCustomFinalizeProc)(TWidgetDownloader self, THTTPChannelClass *in_channel, TSSLClass *in_ssl, TContentClass *in_content, slim_opaque in_auxdata);
	slim_opaque fCustomAux;

	WMNet_HttpsReplyProc fHttpsReplyProc;
	slim_int fHttpsReplyArg;
	slim_int fHttpsReplyType;
};

struct TWidgetDownloaderCustomizeInfo_ {
	slim_bool (*fCustomInitializeProc)(TWidgetDownloader self, THTTPChannelClass *in_channel, TSSLClass *in_ssl, TContentClass *in_content, slim_opaque in_auxdata);
	void (*fCustomFinalizeProc)(TWidgetDownloader self, THTTPChannelClass *in_channel, TSSLClass *in_ssl, TContentClass *in_content, slim_opaque in_auxdata);
	slim_opaque fCustomAux;
};
typedef struct TWidgetDownloaderCustomizeInfo_ TWidgetDownloaderCustomizeInfo;

struct TWidgetDownloaderSessionInheritanceInfo_ {
	slim_char *fURL;
	slim_int   fURLLen;
	slim_byte  *fSSLSession;
	slim_int   fSSLSessionLen;
	slim_int   fAuthTarget;
	slim_int   fAuthType;
	slim_char *fUser;
	slim_int   fUserLen;
	slim_char *fPass;
	slim_int   fPassLen;
	slim_char *fRealm;
	slim_int   fRealmLen;
	slim_char *fChallenge;
	slim_int   fChallengeLen;
	slim_char *fNonce;
	slim_int   fNonceLen;
};
typedef struct TWidgetDownloaderSessionInheritanceInfo_ TWidgetDownloaderSessionInheritanceInfo;

struct TWidgetDownloaderParam_ {
	slim_char *fDownloadURL;
	slim_int fDownloadURLLen;
	slim_char *fProxyHost;
	slim_int fProxyHostLen;
	slim_int fProxyHttpPort;
	slim_int fProxyHttpsPort;
	slim_char *fProxyUser;
	slim_int fProxyUserLen;
	slim_char *fProxyPass;
	slim_int fProxyPassLen;
	slim_char *fPrimaryDns;
	slim_int fPrimaryDnsLen;
	slim_char *fSecondDns;
	slim_int fSecondDnsLen;
	slim_int fHttpConnectTimeout;
	slim_int fHttpRequestTimeout;
	slim_int fHttpResponseTimeout;
	TWidgetDownloaderSessionInheritanceInfo fSession;
};
typedef struct TWidgetDownloaderParam_ TWidgetDownloaderParam;

#define TWidgetDownloader_Lock(h) ((iTWidgetDownloader *)slim_handle_lock((slim_handle)(h)))
#define TWidgetDownloader_Unlock(h) (slim_handle_unlock((slim_handle)(h)))
#define TWidgetDownloader_Locate(h) ((iTWidgetDownloader *)slim_handle_locate((slim_handle)(h)))
#define TWidgetDownloader_Unlocate(h) (slim_handle_unlocate((slim_handle)(h)))

TWidgetDownloader WidgetDownloader_New(TWidgetDownloaderCustomizeInfo *info);
void TWidgetDownloader_Delete(TWidgetDownloader self);
slim_int TWidgetDownloader_Prepare(TWidgetDownloader self, TWidgetDownloaderParam *param);
slim_int TWidgetDownloader_Download(TWidgetDownloader self, slim_int *out_sleep);
slim_opaque TWidgetDownloader_UserData(TWidgetDownloader self);
void TWidgetDownloader_SetUserData(TWidgetDownloader self, slim_opaque in_use_data);
void TWidgetDownloader_SetNotifyStateProc(TWidgetDownloader self, WidgetDownloader_NotifyStateProc in_proc, slim_opaque in_aux_data);
void TWidgetDownloader_SetNotifySSLConfirmProc(TWidgetDownloader self, WidgetDownloader_NotifySSLConfirmProc in_proc, slim_opaque in_aux_data);
slim_int TWidgetDownloader_SetUserAgent(TWidgetDownloader self, slim_char *in_agent, slim_int in_len);
slim_int TWidgetDownloader_ContentType(TWidgetDownloader self, slim_char *out_type, slim_int in_len);
slim_int TWidgetDownloader_ContentLength(TWidgetDownloader self);
slim_int TWidgetDownloader_DownloadedSize(TWidgetDownloader self);
slim_int TWidgetDownloader_DownloadedContent(TWidgetDownloader self, slim_byte *out_buf, slim_int in_buf_len);
void TWidgetDownloader_AbortDownload(TWidgetDownloader self);

void TWidgetDownloader_ReplyHttpsConfirm(TWidgetDownloader self, slim_bool in_confirm);
slim_int TWidgetDownloader_GetStatusCode(TWidgetDownloader self);
slim_int TWidgetDownloader_GetOriginalStatusCode(TWidgetDownloader self);
slim_int TWidgetDownloader_GetURL(TWidgetDownloader self, slim_char *out_url, slim_int in_len);
void TWidgetDownloader_SetDNSServer(TWidgetDownloader self, slim_ip_addr *in_prim, slim_ip_addr *in_sec);

SLIM_END_C_LINKAGE

#endif /* WIDGETDOWNLOADER_H */
