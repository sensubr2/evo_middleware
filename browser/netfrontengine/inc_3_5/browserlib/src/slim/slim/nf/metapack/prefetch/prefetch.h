/*
	prefetch.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file prefetch.h
 * @brief Prefetch header file
 */

#ifndef SLIM_PREFETCH_H
#define SLIM_PREFETCH_H

SLIM_BEGIN_C_LINKAGE

/**
 * Following defines are used TPrefetchManager.
 * SLIM_PREFETCH_DEFAULT_NAME_LEN means header name length.
 * SLIM_PREFETCH_DEFAULT_VALUE_LEN means header value length.
 */
#define SLIM_PREFETCH_DEFAULT_NAME		SLIM_T("X-Moz")
#define SLIM_PREFETCH_DEFAULT_VALUE		SLIM_T("prefetch")
#define SLIM_PREFETCH_DEFAULT_NAME_LEN	5
#define SLIM_PREFETCH_DEFAULT_VALUE_LEN	8
#define SLIM_PREFETCH_EXPIRES_TIME		3600

enum {
	SLIM_PREFETCH_READY = 0,
	SLIM_PREFETCH_REQUESTING,
	SLIM_PREFETCH_COMPLETED,
	SLIM_PREFETCH_ABORTED,
	SLIM_PREFETCH_ERROR
};

/**
 * Information of prefetch state
 */
struct TPrefetchItem_ {
	slim_int fRefCount;				/**< Reference counter */
	slim_int fState;				/**< Prefetch state */
	slim_pix fMetaContentPix;		/**< This member equals TMetaContents pix */
	slim_int fCharSet;				/**< This member is charset of page that there is prefetch URL */
	TURLString fURL;				/**< This member is prefetching URL */
	TURLString fReferer;			/**< This member is referer of page that there is prefetch URL */
};
typedef struct TPrefetchItem_ TPrefetchItem;

typedef slim_bool (*PrefetchManager_IsValidURLProc)(TBrowser *in_browser, TURLString in_url);
typedef slim_int (*PrefetchManager_PrepareRequestProc)(TMetaObjectPool *in_meta_obj_pool, slim_pix in_pix);
/**
 * Metaobject information & Metacontents information
 */
struct TPrefetchManager_ {
	TBrowser *fBrowser;								/**< Pointer of TBrowser */
	TSpecList fItemList;							/**< This member is structure of TPrefetchItem */
	TMetaContentClass fMetaContentClass;			/**< TMetaContentClass  */
	TMetaObjectPool fMetaObjectPool;				/**< Pool information of MetaObject */
	slim_int fExpiresTime;							/**< This member is expires time. Default 3600sec */
	PrefetchManager_IsValidURLProc fIsValidURLProc;	/**< This member is function pointer to remove invalid URL */
	PrefetchManager_PrepareRequestProc fPrepareRequestProc;	/**< This member is function pointer. It is call when prepare requesting */
};
typedef struct TPrefetchManager_ TPrefetchManager;

SLIM_END_C_LINKAGE

#endif /* SLIM_PREFETCH_H */
