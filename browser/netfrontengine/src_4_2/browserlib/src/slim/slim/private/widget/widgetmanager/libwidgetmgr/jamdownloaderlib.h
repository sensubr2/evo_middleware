/*
 * jamdownloaderlib.h
 * Copyright (C) 2006-2007 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */
#if !defined JAMDOWNLOADERLIB_H
#define JAMDOWNLOADERLIB_H

#include <slim/private/widget/widgetmanager/libwidgetmgr/wmnet_glue.h>

SLIM_BEGIN_C_LINKAGE

enum {
	JAMDOWNLOADERLIB_RESULT_ERROR          = -1,
	JAMDOWNLOADERLIB_RESULT_WHOLE_TIMEOUT  = -2,
	JAMDOWNLOADERLIB_RESULT_AUTH_UNKNOWN   = -3,
	JAMDOWNLOADERLIB_RESULT_AUTH_INCORRECT = -4,
	/* if a user select "no" at SSL confirmation dialog */
	JAMDOWNLOADERLIB_RESULT_SSL_TERMINATED = -5, 
	/* other SSL errors */
	JAMDOWNLOADERLIB_RESULT_SSL_ERROR      = -6, 
	JAMDOWNLOADERLIB_RESULT_SSL_MT_COMPETITION = -7,
	JAMDOWNLOADERLIB_RESULT_SIZE_OVER      = -8,
	JAMDOWNLOADERLIB_RESULT_REQUEST_TIMEOUT = -9,
	JAMDOWNLOADERLIB_RESULT_DISCONNECTED_WITHOUT_CONTENT = -10,

	JAMDOWNLOADERLIB_RESULT_BLOCKED = 0,
	JAMDOWNLOADERLIB_RESULT_SSL_HANDSHAKING, /* TWMNet_GetCert() is not available at this result */
	JAMDOWNLOADERLIB_RESULT_SSL_CLIENT_AUTHENTICATING,
	JAMDOWNLOADERLIB_RESULT_OK_HEADER,
	JAMDOWNLOADERLIB_RESULT_OK_CONTENT,
	JAMDOWNLOADERLIB_RESULT_CLOSED,
	JAMDOWNLOADERLIB_RESULTS
};

typedef struct iTJamDownloaderLib_ **TJamDownloaderLib;

typedef void (*TJamDownloaderLib_NotifyProc)(slim_opaque in_arg, slim_int in_result);

typedef struct TJamDownloaderLibParam_{
	TWMNetOption fNetOpt;
}TJamDownloaderLibParam;

/* API */
TJamDownloaderLib JamDownloaderLib_New(TJamDownloaderLibParam *in_param);
void TJamDownloaderLib_Delete(TJamDownloaderLib self);
slim_int TJamDownloaderLib_DownloadedSize(TJamDownloaderLib self);
slim_int TJamDownloaderLib_SetURL(TJamDownloaderLib self, slim_char *in_url, slim_int in_url_len);
void TJamDownloaderLib_SetNotifyStateProc(TJamDownloaderLib self,  TJamDownloaderLib_NotifyProc in_proc, slim_opaque context);
slim_int TJamDownloaderLib_DownloadedContent(TJamDownloaderLib self, slim_byte *out_buf, slim_int in_buf_len);
slim_int TJamDownloaderLib_GetContentLength(TJamDownloaderLib self);
void TJamDownloaderLib_AbortDownload(TJamDownloaderLib self);
slim_int TJamDownloaderLib_GetStatusCode(TJamDownloaderLib self);
slim_int TJamDownloaderLib_GetContentType(TJamDownloaderLib self, slim_char *out_type, slim_int in_len);
slim_int TJamDownloaderLib_GetOriginalStatusCode(TJamDownloaderLib self);
 slim_int TJamDownloaderLib_GetURL(TJamDownloaderLib self, slim_char *out_url, slim_int in_len);
void TJamDownloaderLib_EnableRedirect(TJamDownloaderLib self, slim_bool enable);
void TJamDownloaderLib_SetMaxRedirect(TJamDownloaderLib self, slim_int in_max);
void TJamDownloaderLib_DenyRelativeRedirect(TJamDownloaderLib self, slim_bool deny);
SLIM_END_C_LINKAGE

#endif /* JAMDOWNLOADERLIB_H */

