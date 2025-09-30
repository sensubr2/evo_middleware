/*
	favicon.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef FAVICONMNGR_H
#define FAVICONMNGR_H

SLIM_BEGIN_C_LINKAGE

/* TFavicon */

/* type */
#define	SLIM_FAVICON_TYPE_CONTENT	SLIM_METAOBJ_TYPE_CONTENT
#define	SLIM_FAVICON_TYPE_IMAGE		SLIM_METAOBJ_TYPE_IMAGE

struct TFavicon_ {
	slim_int fType;
	union {
		TContent fContent;
		TWWWImage fImage;
	}u;
};
typedef struct TFavicon_ TFavicon;

/* TFaviconRequestCtx */
struct TFaviconRequestCtx_ {
	TURLString fRequestURL;
	slim_int fURLCharset;
	slim_opaque fRequestKey;
	slim_bool fIsRetry;
};
typedef struct TFaviconRequestCtx_ TFaviconRequestCtx;

/* TFavicon Manager */

enum {
	SLIM_FAVICON_COMPLETED,
	SLIM_FAVICON_ABORTED,
	SLIM_FAVICON_ERROR,
	SLIM_FAVICON_RESULTs
};

/* callback function */
typedef void (*FaviconManager_NotifyCallback)(slim_opaque in_aux, slim_opaque in_req_id, slim_int in_result);

struct TFaviconManager_ {
	TBrowser *fBrowser;
	TMetaContentClass fMetaContentClass;
	TMetaImageClass fMetaImageClass;
	TMetaObjectPool fMetaObjectPool;
	FaviconManager_NotifyCallback fNotifyCallback;
	slim_opaque fNotifyCallbackAux;
};
typedef struct TFaviconManager_ TFaviconManager;

/* API */
#define TFaviconManager_RequestFaviconContent(self, in_pane, in_req_key, out_req_id)	TFaviconManager_RequestFavicon((self), (in_pane), SLIM_FAVICON_TYPE_CONTENT, (in_req_key), (out_req_id))
#define TFaviconManager_RequestFaviconImage(self, in_pane, in_req_key, out_req_id)	TFaviconManager_RequestFavicon((self), (in_pane), SLIM_FAVICON_TYPE_IMAGE, (in_req_key), (out_req_id))

SLIM_END_C_LINKAGE
#endif
