/*
 * jamdownloaderlib.c
 * Copyright (C) 2006-2010 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */
#include <slim/libcore.h>
#include <slim/libinet.h>
#include <slim/ssl/ssl.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wmnet_glue.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/jamdownloaderlib_p.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

/* Function Type */
#define JAM_API

enum {
	SLIM_JAM_MIDP_DOWNLOADER_OPEN,
	SLIM_JAM_MIDP_DOWNLOADER_DOWNLOAD,
	SLIM_JAM_MIDP_DOWNLOADER_HEADER_DOWNLOADED,
	SLIM_JAM_MIDP_DOWNLOADER_DOWNLOADED,
	SLIM_JAM_MIDP_DOWNLOADER_FINISH
};

/* API */
/**
 * @brief Creates an instance of TJamDownloaderLib.
 *
 * @return  Address of TJamDownloaderLib.
 */
JAM_API TJamDownloaderLib
JamDownloaderLib_New(TJamDownloaderLibParam *in_param)
{
	TJamDownloaderLib self;
	iTJamDownloaderLib *iself;
	iWMNetCIOContext context;

	if (in_param == slim_nil) {
		/* TODO */
	}
		
	self = (TJamDownloaderLib)slim_handle_alloc(sizeof(iTJamDownloaderLib));
	if (self == slim_nil) {
		return slim_nil;
	}

	slim_memset(&context, 0, sizeof(struct iWMNetCIOContext));
	
	iself = TJamDownloaderLib_Lock(self);
	iself->fUrl = slim_nil;
	iself->fState = SLIM_JAM_MIDP_DOWNLOADER_OPEN;
	iself->fStatusCode = -1;
	iself->fResult = 0;
	iself->fWMNetClass = TWMNetClass_New(&context);

	if (iself->fWMNetClass == slim_nil) {
		goto bailout;
	}
	TWMNetClass_SetOption(iself->fWMNetClass, &in_param->fNetOpt);
	TJamDownloaderLib_Unlock(self);

	return self;
	
bailout:
	TJamDownloaderLib_Unlock(self);
	appjam_handle_free((slim_handle)self);
	return slim_nil;
}


/**
 * @brief Delete instance of TJamDownloaderLib.
 *
 * @param[in, out]  self Instance of TJamDownloaderLib.
 */
JAM_API void
TJamDownloaderLib_Delete(TJamDownloaderLib self)
{
	iTJamDownloaderLib *iself;

	SLIM_ASSERT(self);

	iself = TJamDownloaderLib_Lock(self);
	if (iself->fUrl) {
		appjam_memory_free(iself->fUrl);
	}
	if (iself->fState != SLIM_JAM_MIDP_DOWNLOADER_OPEN) {
		TWMNet_Close(iself->fWMNet);
	}
	
	TWMNetClass_Finalize(iself->fWMNetClass);
	TJamDownloaderLib_Unlock(self);

	slim_handle_free((slim_handle)self);
	return;
}

/**
 * @brief Abort Downloading.
 * 
 * @param[in,out] self Instance of TJamDownloaderLib.
 *
 */
JAM_API void
TJamDownloaderLib_AbortDownload(TJamDownloaderLib self) 
{
	iTJamDownloaderLib *iself;

	SLIM_ASSERT(self);

	iself = TJamDownloaderLib_Lock(self);

	switch (iself->fState) {
	case SLIM_JAM_MIDP_DOWNLOADER_DOWNLOAD:
	case SLIM_JAM_MIDP_DOWNLOADER_HEADER_DOWNLOADED:
		TWMNet_Close(iself->fWMNet);
		iself->fState = SLIM_JAM_MIDP_DOWNLOADER_OPEN;
		iself->fStatusCode = -1;
		iself->fResult = 0;
		break;
	default:
		break;
	}
	
	TJamDownloaderLib_Unlock(self);
}

/**
 * @brief Get a size of content that has been downloaded.
 * 
 * Downloaded size can be acquired after HTTP header has been
 * received.
 * If called when header is not received yet, -1 is returned.
 * @param[in,out] self Instance of TJamDownloaderLib.
 *
 * @return size of downloaded content.
 */
JAM_API slim_int
TJamDownloaderLib_DownloadedSize(TJamDownloaderLib self) 
{
	slim_int size;
	iTJamDownloaderLib *iself;
	
	SLIM_ASSERT(self);

	iself = TJamDownloaderLib_Lock(self);
	switch (iself->fState) {
	case SLIM_JAM_MIDP_DOWNLOADER_OPEN:
	case SLIM_JAM_MIDP_DOWNLOADER_DOWNLOAD:
		size = -1;
		break;
	case SLIM_JAM_MIDP_DOWNLOADER_HEADER_DOWNLOADED:
	case SLIM_JAM_MIDP_DOWNLOADER_DOWNLOADED:
		size = TWMNet_GetCurrentSize(iself->fWMNet);
		break;
	default:
		size = -1;
		break;
	}
	
	TJamDownloaderLib_Unlock(self);
	
	return size;
}

/**
 * @brief Set a URL of download content.
 * 
 * @param[in,out] self Instance of TJamDownloaderLib.
 * @param[in]     in_url URL.
 * @param[in]     in_url_len length of URL.
 *
 * @return erroe code.
 */
JAM_API slim_int 
TJamDownloaderLib_SetURL(TJamDownloaderLib self, slim_char *in_url, slim_int in_url_len)
{
	iTJamDownloaderLib *iself;
	
	SLIM_ASSERT(self);
	
	if (!slim_ss_iprefix_ss(in_url, in_url_len, SLIM_T("http://"), 7) && !slim_ss_iprefix_ss(in_url, in_url_len, SLIM_T("https://"), 8)) {
		return SLIM_E_INVAL;
	}

	iself = TJamDownloaderLib_Lock(self);
	
	iself->fUrl = appjam_memory_alloc(in_url_len);
	if (!iself->fUrl) {
		TJamDownloaderLib_Unlock(self);
		return SLIM_E_NOMEM;
	}
	slim_memcpy(iself->fUrl, in_url, in_url_len);
	iself->fUrlLen = in_url_len;
	TJamDownloaderLib_Unlock(self);
	
	return SLIM_E_OK;
}

/**
 * @brief Set a CALLBACK of notify net state.
 * 
 * @param[in,out] self Instance of TJamDownloaderLib.
 * @param[in]     in_proc CALLBACK.
 * @param[in]     in_context Context of callback.
 *
 */
JAM_API void
TJamDownloaderLib_SetNotifyStateProc(TJamDownloaderLib self,  TJamDownloaderLib_NotifyProc in_proc, slim_opaque in_context)
{
	iTJamDownloaderLib *iself;
	
	SLIM_ASSERT(self);
	iself = TJamDownloaderLib_Lock(self);
	iself->fNotifyProc = in_proc;
	iself->fContext = in_context;
	TJamDownloaderLib_Unlock(self);
	
}

/**
 * @brief Get a size of content.
 *
 * Content length can be acquired after HTTP header has been
 * received.
 * If called when header is not received yet, -1 is returned.
 * 
 * @param[in,out] self Instance of TJamDownloaderLib.
 *
 * @return Size of content.
 */
JAM_API slim_int
TJamDownloaderLib_GetContentLength(TJamDownloaderLib self)
{
	iTJamDownloaderLib *iself;
	slim_int size;
	
	SLIM_ASSERT(self);
	iself = TJamDownloaderLib_Lock(self);

	switch (iself->fState) {
	case SLIM_JAM_MIDP_DOWNLOADER_OPEN:
	case SLIM_JAM_MIDP_DOWNLOADER_DOWNLOAD:
		size = -1;
		break;
	case SLIM_JAM_MIDP_DOWNLOADER_HEADER_DOWNLOADED:
	case SLIM_JAM_MIDP_DOWNLOADER_DOWNLOADED:
		size = TWMNet_GetContentLength(iself->fWMNet);
		break;
	default:
		size = -1;
		break;
	}
	TJamDownloaderLib_Unlock(self);
	
	return size;
}

/**
 * @brief Get a downloaded content.
 * 
 * @param[in,out] self Instance of TJamDownloaderLib.
 * @param[out]    out_buf set the downloaded content.
 * @param[in]     in_buf_size size of downloaded content.
 *
 * @return Size of content.
 */
JAM_API slim_int 
TJamDownloaderLib_DownloadedContent(TJamDownloaderLib self, slim_byte *out_buf, slim_int in_buf_len)
{
	iTJamDownloaderLib *iself;
	slim_int size;
	
	SLIM_ASSERT(self);
	iself = TJamDownloaderLib_Lock(self);

	if (iself->fState != SLIM_JAM_MIDP_DOWNLOADER_DOWNLOADED) {
		size = -1;
		goto bailout;
	}

	if (!out_buf) {
		size = TWMNet_GetAvailableSize(iself->fWMNet);
	} else {
		size = TWMNet_GetAvailableSize(iself->fWMNet);
		SLIM_ASSERT(size == in_buf_len);
		TWMNet_ReadContent(iself->fWMNet, out_buf, size);
	}

bailout:	
	TJamDownloaderLib_Unlock(self);
	return size;
	
}

/**
 * @brief Get status code.
 * 
 * @param[in,out] self Instance of TJamDownloaderLib.
 *
 * @return status code.
 */
JAM_API slim_int
TJamDownloaderLib_GetStatusCode(TJamDownloaderLib self)
{
	iTJamDownloaderLib *iself;
	slim_int status_code;

	SLIM_ASSERT(self);

	iself = TJamDownloaderLib_Locate(self);
	status_code = iself->fStatusCode;
	TJamDownloaderLib_Unlocate(self);

	return status_code;
}

/**
 * @brief Get content type.
 * 
 * @param[in,out] self Instance of TJamDownloaderLib.
 * @param[out]    out_type Content type is set.
 * @param[in]     in_len Length of out_type.
 *
 * @return length of content type.
 */
JAM_API slim_int
TJamDownloaderLib_GetContentType(TJamDownloaderLib self, slim_char *out_type, slim_int in_len)
{
	iTJamDownloaderLib *iself;
	slim_int len;

	SLIM_ASSERT(self);

	iself = TJamDownloaderLib_Lock(self);
	len = TWMNet_GetContentType(iself->fWMNet, out_type, in_len);
	TJamDownloaderLib_Unlock(self);

	return len;
}

/**
 * @brief Get original status code.
 * 
 * @param[in]  self Instance of TJamDownloaderLib.
 *
 * @return original status code.
 */
JAM_API slim_int
TJamDownloaderLib_GetOriginalStatusCode(TJamDownloaderLib self)
{
	iTJamDownloaderLib *iself;
	slim_int status_code;

	SLIM_ASSERT(self);

	iself = TJamDownloaderLib_Locate(self);
	status_code = TWMNet_GetOriginalStatusCode(iself->fWMNet);
	TJamDownloaderLib_Unlocate(self);

	return status_code;
}

/**
 * @brief Get current url.
 * 
 * @param[in,out] self Instance of TJamDownloaderLib.
 * @param[out]    out_url current url is set
 * @param[in]     in_len Max Length of url.
 *
 * @return length of current url.
 */
JAM_API slim_int
TJamDownloaderLib_GetURL(TJamDownloaderLib self, slim_char *out_url, slim_int in_len)
{
	iTJamDownloaderLib *iself;
	slim_int len;

	SLIM_ASSERT(self);

	iself = TJamDownloaderLib_Lock(self);
	len = TWMNet_GetURL(iself->fWMNet, out_url, in_len);
	TJamDownloaderLib_Unlock(self);

	return len;
}

/**
 * @brief enable redirction.
 * 
 * @param[in,out] self Instance of TJamDownloaderLib.
 * @param[in]     enable  true or false
 *
 */
void
TJamDownloaderLib_EnableRedirect(TJamDownloaderLib self, slim_bool enable)
{
	iTJamDownloaderLib *iself;

	SLIM_ASSERT(self);

	iself = TJamDownloaderLib_Lock(self);
	TWMNet_EnableRedirect(iself->fWMNet, enable);
	TJamDownloaderLib_Unlock(self);

}

/**
 * @brief set max time for redirection
 * 
 * @param[in,out] self Instance of TJamDownloaderLib.
 * @param[in]     in_max  times for redirection
 *
 */
void
TJamDownloaderLib_SetMaxRedirect(TJamDownloaderLib self, slim_int in_max)
{
	iTJamDownloaderLib *iself;

	SLIM_ASSERT(self);

	iself = TJamDownloaderLib_Lock(self);
	TWMNet_SetMaxRedirect(iself->fWMNet, in_max);
	TJamDownloaderLib_Unlock(self);
}
/**
 * @brief deny relative redirection
 * 
 * @param[in,out] self Instance of TJamDownloaderLib.
 * @param[in]     deny  true or false
 *
 */
void
TJamDownloaderLib_DenyRelativeRedirect(TJamDownloaderLib self, slim_bool deny)
{
	iTJamDownloaderLib *iself;

	SLIM_ASSERT(self);

	iself = TJamDownloaderLib_Lock(self);
	TWMNet_DenyRelativeRedirect(iself->fWMNet, deny);
	TJamDownloaderLib_Unlock(self);
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */
