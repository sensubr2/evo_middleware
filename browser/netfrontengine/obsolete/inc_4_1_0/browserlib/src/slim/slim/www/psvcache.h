/*
	psvcache.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_INET_PSVCACHE_H
#define SLIM_INET_PSVCACHE_H

SLIM_BEGIN_C_LINKAGE

/* configuration */
#ifndef SLIM_CONFIG_PAGESAVE_CACHE_HASHSIZE
#define SLIM_CONFIG_PAGESAVE_CACHE_HASHSIZE 256
#endif

/* data */
struct TPageSaveCacheEntry_ {
	slim_opaque fHashNext;
	TURLString fURL;
};
typedef struct TPageSaveCacheEntry_ TPageSaveCacheEntry;

/* flags (not serialized) */
#define SLIM_PSCACHE_FLAG_OBSOLETE				0x00000001
#define SLIM_PSCACHE_FLAG_COLLECTED				0x00000002
#define SLIM_PSCACHE_FLAG_VALIDATED				0x00000004

#define SLIM_PSCACHE_FLAG_IMAGE_REQUESTED		0x00000010
#define SLIM_PSCACHE_FLAG_EXTCSS_REQUESTED		0x00000020
#define SLIM_PSCACHE_FLAG_EXTSCRIPT_REQUESTED	0x00000040
#define SLIM_PSCACHE_FLAG_NSPSTREAM_REQUESTED	0x00000080
#define SLIM_PSCACHE_FLAG_IMAGE_LACKED			0x00000100
#define SLIM_PSCACHE_FLAG_EXTCSS_LACKED			0x00000200
#define SLIM_PSCACHE_FLAG_EXTSCRIPT_LACKED		0x00000400
#define SLIM_PSCACHE_FLAG_NSPSTREAM_LACKED		0x00000800

#define SLIM_PSCACHE_FLAG_COLLECT_MASK			0x00000FF2

/* flags (serialized) */
#define SLIM_PSCACHE_FLAG_PARTIAL				0x00010000
#define SLIM_PSCACHE_FLAG_HISTORY_ONLY			0x00020000
#define SLIM_PSCACHE_FLAG_MEMORY_ONLY			0x00040000
#define SLIM_PSCACHE_FLAG_EXPIRES				0x00080000
#define SLIM_PSCACHE_FLAG_REVALIDATE			0x00100000
#define SLIM_PSCACHE_FLAG_ALIAS_ANON			0x00200000
#define SLIM_PSCACHE_FLAG_ALIAS_REDIRECT		0x00400000

#define SLIM_PSCACHE_FLAG_SERIALIZE_MASK		0xFFFF0000

struct TPageSaveCacheInfo_ {
	slim_int fFlag;
	TFixedString fFileName;
	slim_int fFileIdentifier;
	slim_int fFormat;
	slim_pix fSameFilePrevInfoPix;
	slim_pix fSameFileNextInfoPix;
	slim_int fItemStart;
	slim_int fItemEnd;
	slim_time fVisitTime;
	slim_time fExpireTime;
	slim_int fStatusCode;
	slim_int fContentLength;
	TString fValidatorETag;
	TString fValidatorDate;
};
typedef struct TPageSaveCacheInfo_ TPageSaveCacheInfo;

struct TPageSaveCacheHTTPCallbackTable_ {
	slim_int (*fDetermineRetrieverProc)(struct TContentChannelClass_ *in_class, TURLString in_url, slim_int in_method, TPostData in_post_data, slim_int in_cache_mode, slim_int in_flag, slim_int *out_cache_type);
	HTTPChannel_FindCacheProc fFindCacheProc;
	HTTPChannel_GetCoreSpecInfoProc fGetCoreSpecInfoProc;
	HTTPChannel_TidyCoreSpecInfoProc fTidyCoreSpecInfoProc;
	THTTPChannel_UseOrStickCacheProc fUseOrStickCacheProc;
	THTTPChannel_ReadCacheProc fReadCacheProc;
	THTTPChannel_DeleteCacheProc fDeleteCacheProc;
};
typedef struct TPageSaveCacheHTTPCallbackTable_ TPageSaveCacheHTTPCallbackTable;

#define SLIM_PSCACHE_MODE_FLAG_USE_HTTPCACHE	0x00000001
#define SLIM_PSCACHE_MODE_FLAG_USE_PSCACHE		0x00000002
#define SLIM_PSCACHE_MODE_FLAG_FOR_COLLECTING	0x00000004

#define SLIM_PSCACHE_MODE_DISABLE			(SLIM_PSCACHE_MODE_FLAG_USE_HTTPCACHE)
#define SLIM_PSCACHE_MODE_BROWSE_SINGLE		(SLIM_PSCACHE_MODE_FLAG_USE_PSCACHE)
#define SLIM_PSCACHE_MODE_BROWSE_HYBRID		(SLIM_PSCACHE_MODE_FLAG_USE_HTTPCACHE	| \
											 SLIM_PSCACHE_MODE_FLAG_USE_PSCACHE)
#define SLIM_PSCACHE_MODE_COLLECT_SINGLE	(SLIM_PSCACHE_MODE_FLAG_USE_PSCACHE		| \
											 SLIM_PSCACHE_MODE_FLAG_FOR_COLLECTING)
#define SLIM_PSCACHE_MODE_COLLECT_HYBRID	(SLIM_PSCACHE_MODE_FLAG_USE_HTTPCACHE	| \
											 SLIM_PSCACHE_MODE_FLAG_USE_PSCACHE		| \
											 SLIM_PSCACHE_MODE_FLAG_FOR_COLLECTING)

struct TPageSaveCache_ {
	TTree fTree;
	slim_pix fRoot;
	THash fHash;
	slim_opaque fHashTable[SLIM_CONFIG_PAGESAVE_CACHE_HASHSIZE];
	TBrowserPageSaveInfoClass *fPageSaveInfoClass;
	TBrowserPageSaveInfo fPageSaveInfo;
	slim_int fMode;
	TContentClass *fContentClass;
	THTTPChannelClass *fHTTPChannelClass;
	TPageSaveCacheHTTPCallbackTable fPSCCallbackTable;
	TPageSaveCacheHTTPCallbackTable fDefaultCallbackTable;
	slim_int (*fGetFileIdentifierProc)(TFixedString in_filename);
	void (*fNotifyFileIdentifierProc)(TFixedString in_filename, slim_int in_identifier);

	slim_pix fPrevItemPix;	/* context info in registering */
};

struct TPageSaveCacheCookie_ {
	TPageSaveCache *fCache;
	slim_int fState;
	TString fBasePath;
	TFixedString fFileName;
	slim_int fVersion;
	slim_int fFileIdentifier;
	slim_pix fHeadInfoPix;
	slim_pix fCurInfoPix;
};
typedef struct TPageSaveCacheCookie_ TPageSaveCacheCookie;


/* API */
#define TBrowser_PageSaveCacheMode(self) ((self)->fPageSaveCache.fMode)
#define TBrowser_PageSaveCacheCookieNextFileName(self, in_cookie) (TPageSaveCacheCookie_NextFileName((in_cookie), &(self)->fPageSaveCache))
#define TBrowser_PageSaveCacheSerialize(self, in_cookie, out_buf, in_len) (TPageSaveCache_Serialize(&(self)->fPageSaveCache, (in_cookie), (out_buf), (in_len)))
#define TBrowser_PageSaveCacheDeserialize(self, in_cookie, in_buf, in_len) (TPageSaveCache_Deserialize(&(self)->fPageSaveCache, (in_cookie), (in_buf), (in_len)))
#define TBrowser_PageSaveCacheUnserialize(self,cookie,buf,len) TBrowser_PageSaveCacheDeserialize((self),(cookie),(buf),(len))
#define TBrowser_PageSaveCacheMakeEmpty(self) (TPageSaveCache_MakeEmpty(&(self)->fPageSaveCache))

SLIM_END_C_LINKAGE
#endif

