/*
	slim_cache.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>

#ifdef SLIM_CONFIG_USE_HTTP

#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
extern slim_bool gInMemCrisisHandling;
#endif /* STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP */

/*--------------
	For Debug
 --------------*/

#ifdef SLIM_CONFIG_HTTP_CACHE_DEBUG
static void
THTTP_CACHE_DP_URL(THTTPCache *iself, TURLString url)
{
	slim_char *s;
	if (url) {
		s = TURLString_Locate(url);
		THTTP_CACHE_DP(iself, ("	URL = %s", s));
		TURLString_Unlocate(url);
	}
}
static void
THTTP_CONTENT_CACHE_DP_URL(THTTPContentCache *iself, TURLString url)
{
	slim_char *s;
	if (url) {
		s = TURLString_Locate(url);
		THTTP_CACHE_DP(iself, ("	URL = %s", s));
		TURLString_Unlocate(url);
	}
}
#else
#define THTTP_CACHE_DP_URL(iself, url) 			((void)0)
#define THTTP_CONTENT_CACHE_DP_URL(iself, url)	((void)0)
#endif /* SLIM_CONFIG_HTTP_CACHE_DEBUG */

#ifdef SLIM_CONFIG_USE_CACHE_EXCLUSION_LIST

slim_bool THTTPCache_CheckExcludeByURLSuffix(THTTPChannelClass *in_class,TURLString in_url)
{
	
	slim_char *s;
	slim_int result = 0;
	slim_pix pix;
	slim_bool skip_cache = slim_false;
	
	/* activate the return here to switch off the mechanism */
	/* return skip_cache; */
	
	s = TURLString_Locate(in_url);
	SLIM_DP(("	THTTPCache_CheckExcludeByURLSuffix -> URL=%s", s));
	
	pix=TSpecList_First(&in_class->fExcludedList);
	while (pix)
	{
		slim_char *t;
		slim_char* exclude_suffix;
		TString Texclude_suffix ;
		TSpecList_GetItem(&in_class->fExcludedList,pix,&Texclude_suffix);
		
		exclude_suffix=TString_Lock(Texclude_suffix);
		

		t = slim_strstr(s, exclude_suffix);
		if (t)
			result = !slim_strcmp(t, exclude_suffix);
	
		if (t && result)
		{
			SLIM_DP(("   -> contains \"%s\" ... excluding from cache.", exclude_suffix));
			skip_cache = slim_true;
		}
		TString_Unlock(Texclude_suffix);
		pix=TSpecList_Next(&in_class->fExcludedList,pix);
	}

	TURLString_Unlocate(in_url);	
	
	return skip_cache;
}


#endif /* SLIM_CONFIG_USE_CACHE_EXCLUSION_LIST*/


/*------------------
	THTTPCacheKey
 ------------------*/

void
THTTPCacheKey_Tidy(THTTPCacheKey *iself, slim_bool in_new)
{
	if (!in_new) {
		if (iself->fURL != slim_nil)
			TURLString_Delete(iself->fURL);
		if (iself->fPostData != slim_nil)
			TPostData_Delete(iself->fPostData);
	}

	iself->fURL = slim_nil;
	iself->fMethod = -1;
	iself->fPostData = slim_nil;
}

slim_bool
THTTPCacheKey_DeepCopy(THTTPCacheKey *iself, THTTPCacheKey *in_src)
{
	SLIM_ASSERT(in_src->fURL != slim_nil);

	iself->fURL = URLString_NewUS(in_src->fURL);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (iself->fURL == slim_nil)
		goto failure;
#endif

	iself->fMethod = in_src->fMethod;

	if (in_src->fPostData != slim_nil) {
		iself->fPostData = TPostData_Duplicate(in_src->fPostData);
		if (iself->fPostData == slim_nil)
			goto failure;
	}

	return slim_true;

failure:
	THTTPCacheKey_Tidy(iself, slim_false);

	return slim_false;
}

slim_bool
THTTPCacheKey_Equal(THTTPCacheKey *iself, THTTPCacheKey *in_key)
{
	SLIM_ASSERT(iself->fURL != slim_nil);
	SLIM_ASSERT(in_key->fURL != slim_nil);

	if (!TURLString_EqualUS(iself->fURL, in_key->fURL))
		return slim_false;

	if (iself->fMethod != in_key->fMethod)
		return slim_false;

	if (iself->fMethod != SLIM_HTTP_METHOD_POST)
		return slim_true;

	return (iself->fPostData != slim_nil && 
			in_key->fPostData != slim_nil &&
			TPostData_Equal(iself->fPostData, in_key->fPostData));
}


/*-------------------
	THTTPCacheInfo
 -------------------*/

#ifdef SLIM_CONFIG_USE_L2CACHE
static void
THTTPCacheInfo_Tidy(THTTPCacheInfo *iself, slim_bool in_new)
{
	if (!in_new) {
		if (iself->fBase.fValidatorETag != slim_nil)
			TString_Delete(iself->fBase.fValidatorETag);
		if (iself->fBase.fValidatorDate != slim_nil)
			TString_Delete(iself->fBase.fValidatorDate);
	}

	slim_memset(iself, 0, sizeof(THTTPCacheInfo));

	iself->fContentType = SLIM_MIME_UNCERTAIN;
}
#endif

/*--------------------
	THTTPCacheEntry
 --------------------*/

void
THTTPCacheEntry_Tidy(THTTPCacheEntry *iself, slim_bool in_new)
{
	iself->fHashNext = (slim_opaque)slim_pix_nil;
	iself->fFlag = SLIM_FLAG_NONE;

	THTTPCacheKey_Tidy(&iself->fKey, in_new);
}


/*----------------------
	THTTPLxCacheEntry
 ----------------------*/

static void
THTTPLxCacheEntry_Tidy(THTTPLxCacheEntry *iself, slim_bool in_new)
{
	iself->fSticky = 0;
	iself->fEntrySize = 0;
	iself->fInfoSize = 0;
	iself->fContentSize = 0;

	THTTPCacheEntry_Tidy(&iself->fBase, in_new);
}

#define THTTPLxCacheEntry_URL(iself)				(THTTPCacheEntry_URL(&(iself)->fBase))
#define THTTPLxCacheEntry_Method(iself)				(THTTPCacheEntry_Method(&(iself)->fBase))
#define THTTPLxCacheEntry_PostData(iself)			(THTTPCacheEntry_URL(&(iself)->fBase))
#define THTTPLxCacheEntry_URLLen(iself)				(THTTPCacheEntry_URLLen(&(iself)->fBase))
#define THTTPLxCacheEntry_PostDataLen(iself)		(THTTPCacheEntry_PostDataLen(&(iself)->fBase))

#define THTTPLxCacheEntry_IsDoNotPurge(iself)		(THTTPCacheEntry_IsDoNotPurge(&(iself)->fBase))
#define THTTPLxCacheEntry_SetDoNotPurge(iself, set)	(THTTPCacheEntry_SetDoNotPurge(&(iself)->fBase, set))

#define THTTPLxCacheEntry_Sticky(iself)				((iself)->fSticky)
#define THTTPLxCacheEntry_EntrySize(iself)			((iself)->fEntrySize)
#define THTTPLxCacheEntry_InfoSize(iself)			((iself)->fInfoSize)
#define THTTPLxCacheEntry_ContentSize(iself)		((iself)->fContentSize)
#define THTTPLxCacheEntry_Key(iself)				(&(iself)->fKey)

#define THTTPLxCacheEntry_Stick(iself, stick)		((iself)->fSticky += (stick))


/*--------------------
	Hash Operations
 --------------------*/

static slim_opaque
slim_htcache_get_hash_key(void *in_located_item)
{
	return (slim_opaque)in_located_item;
}

static slim_int
slim_htcache_item_hash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	THTTPCacheEntry *entry;

	entry = (THTTPCacheEntry *)in_item_key;

	return TURLString_Hash(entry->fKey.fURL);
}

static slim_int
slim_htcache_ext_hash(slim_opaque in_ext_key)
{
	THTTPCacheKey *key;

	key = (THTTPCacheKey *)in_ext_key;

	return TURLString_Hash(key->fURL);
}

static slim_bool
slim_htcache_hash_equal(slim_opaque in_key_coll, slim_opaque in_item_key, 
						slim_opaque in_ext_key, slim_int in_full_hash)
{
	THTTPCacheEntry *entry;
	THTTPCacheKey *key;

	entry = (THTTPCacheEntry *)in_item_key;
	key = (THTTPCacheKey *)in_ext_key;

	return THTTPCacheKey_Equal(&entry->fKey, key);
}

static void *
slim_htcache_hash_lock(slim_opaque in_item_coll, slim_opaque in_item)
{
	return TSpecList_LocateItem((TSpecList *)in_item_coll, (slim_pix)in_item);
}

static void
slim_htcache_hash_unlock(slim_opaque in_item_coll, slim_opaque in_item)
{
	TSpecList_UnlocateItem((TSpecList *)in_item_coll, (slim_pix)in_item);
}

static void
slim_htcache_hash_insert(THash *iself, slim_pix in_pix, THTTPCacheEntry *in_entry, slim_bool in_only_one)
{
	slim_pix pix;
	slim_int hash;

	pix = (slim_pix)THash_Find1(iself, (slim_opaque)&in_entry->fKey, &hash);
	if (pix != slim_pix_nil && in_only_one) {
		SLIM_ASSERT(slim_false);
		return;
	}

	THash_Insert1(iself, (slim_opaque)in_pix, in_entry, hash);
}

static slim_pix
slim_htcache_hash_find(THash *iself, THTTPCacheKey *in_key)
{
	return (slim_pix)THash_Find1(iself, (slim_opaque)in_key, slim_nil);
}

static void
slim_htcache_hash_remove(THash *iself, slim_pix in_pix)
{
	THash_Remove1(iself, (slim_opaque)in_pix);
}


/*------------------------
	Cache Base Function
 ------------------------*/

static slim_bool
THTTPCache_BaseInitialize(THTTPCache *iself, slim_int in_entry_size, slim_int in_limit_entries,
						  slim_int in_limit_total_size, slim_int in_limit_content_size)
{
	slim_bool succeed;

	SLIM_ASSERT(iself != slim_nil);
	SLIM_ASSERT(in_entry_size >= sizeof(THTTPCacheEntry));

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
	succeed = TSpecList_Initialize(&iself->fList, in_entry_size);
	SLIM_FROM_POP();

	if (succeed) {
		THash_Initialize(
			&iself->fHash, SLIM_HTTP_CACHE_HASHSIZE, 
			SLIM_OFFSETOF(THTTPCacheEntry, fHashNext), (slim_opaque)&iself->fList, slim_nil, 
			slim_htcache_get_hash_key, slim_htcache_item_hash, slim_htcache_ext_hash, 
			slim_htcache_hash_equal, slim_htcache_hash_lock, slim_htcache_hash_unlock, &iself->fHashTable[0]);
		iself->fLimitEntries = in_limit_entries;
		iself->fLimitTotalSize = in_limit_total_size;
		iself->fLimitContentSize = in_limit_content_size;
		iself->fStoreHeader = SLIM_HTTP_CACHE_DEFAULT_STORE_HEADER;
	}

#ifdef SLIM_CONFIG_HTTP_CACHE_DEBUG
#ifdef SLIM_CONFIG_HTTP_CACHE_DEBUG_PRINTF_INTERNAL
	iself->fPrintfProc = slimDebugPrintfPeer;
	iself->fNotifyProc = slimDebugPrintfPeer;
#else
	iself->fPrintfProc = slim_nil;
	iself->fNotifyProc = slim_nil;
#endif /* SLIM_CONFIG_HTTP_CACHE_DEBUG_PRINTF_INTERNAL */
#endif /* SLIM_CONFIG_HTTP_CACHE_DEBUG */

	return succeed;
}

static void
THTTPCache_BaseFinalize(THTTPCache *iself)
{
	THash_Finalize(&iself->fHash);
	TSpecList_Finalize(&iself->fList);
}


/*---------------
	THTTPCache
 ---------------*/

static slim_bool
THTTPCache_SetLimitSize(THTTPCache *iself, slim_int *inout_limit_entries, slim_int *inout_limit_total_size,
						slim_int *inout_limit_content_size)
{
	slim_bool purge = slim_false;
	if (!iself)
		return slim_false;
	
	if (*inout_limit_entries >= 0) {
		iself->fLimitEntries = *inout_limit_entries;
		purge = slim_true;
	} else {
		*inout_limit_entries = iself->fLimitEntries;
	}
	if (*inout_limit_total_size >= 0) {
		iself->fLimitTotalSize = *inout_limit_total_size;
		purge = slim_true;
	} else {
		*inout_limit_total_size = iself->fLimitTotalSize;
	}
	if (*inout_limit_content_size >= 0) {
		iself->fLimitContentSize = *inout_limit_content_size;
		purge = slim_true;
	} else {
		*inout_limit_content_size = iself->fLimitContentSize;
	}
	return purge;
}

/* THTTPCache debug method */
#ifdef SLIM_CONFIG_HTTP_CACHE_DEBUG
void
THTTPCache_SetDebugProc(THTTPCache *iself,
						void (*in_printf_proc)(char *in_format, ...),
						THTTPCache_NotifyProc in_notify_proc)
{
	slim_pix pix;
	TSpecList *list;
	if (!iself)
		return;
	list = &iself->fList;
	iself->fPrintfProc = in_printf_proc;
	iself->fNotifyProc = in_notify_proc;
	
	/* special case. set debug proc after l2 start (l2 cache read) */
	pix = TSpecList_First(list);
	while (pix) {
		THTTP_CACHE_NTFY(iself, CACHE_NTFY_ADD, pix);
		pix = TSpecList_Next(list, pix);
	}
}
#endif /* SLIM_CONFIG_HTTP_CACHE_DEBUG */


/*=============
	L1 Cache
 =============*/

/*----------------------
	THTTPL1CacheEntry
 ----------------------*/

static void
THTTPL1CacheEntry_Tidy(THTTPL1CacheEntry *iself, slim_bool in_new)
{
	THTTPLxCacheEntry_Tidy(&iself->fBase, in_new);

	if (!in_new) {
		if (iself->fCoreSpec != slim_nil)
			TContentCoreSpec_Delete(iself->fCoreSpec);
	}

	iself->fCoreSpec = slim_nil;
}

#define THTTPL1CacheEntry_URL(iself)				(THTTPLxCacheEntry_URL(&(iself)->fBase))
#define THTTPL1CacheEntry_EntrySize(iself)			(THTTPLxCacheEntry_EntrySize(&(iself)->fBase))
#define THTTPL1CacheEntry_InfoSize(iself)			(THTTPLxCacheEntry_InfoSize(&(iself)->fBase))
#define THTTPL1CacheEntry_ContentSize(iself)		(THTTPLxCacheEntry_ContentSize(&(iself)->fBase))
#define THTTPL1CacheEntry_Sticky(iself)				(THTTPLxCacheEntry_Sticky(&(iself)->fBase))

#define THTTPL1CacheEntry_IsDoNotPurge(iself)		(THTTPLxCacheEntry_IsDoNotPurge(&(iself)->fBase))
#define THTTPL1CacheEntry_SetDoNotPurge(iself, set)	(THTTPLxCacheEntry_SetDoNotPurge(&(iself)->fBase, set))

#define THTTPL1CacheEntry_Stick(iself, stick)		(THTTPLxCacheEntry_Stick(&(iself)->fBase, stick))

#define THTTPL1CacheEntry_CoreSpec(iself)			((iself)->fCoreSpec)
#define THTTPL1CacheEntry_TotalSize(iself)			(THTTPL1CacheEntry_EntrySize(iself) + THTTPL1CacheEntry_InfoSize(iself) + THTTPL1CacheEntry_ContentSize(iself))


/*-----------------
	THTTPL1Cache
 -----------------*/

static slim_bool
THTTPL1Cache_Start(THTTPL1Cache *iself)
{
	THTTP_CACHE_DP(&iself->fBase, ("[L1] Start"));

	iself->fTotalContentSize = iself->fTotalSize = 0;
	iself->fTotalStickedContentSize = iself->fTotalStickedSize = 0;

	return slim_true;
}

static void
THTTPL1Cache_GetInfo(THTTPL1Cache *iself, slim_pix in_pix, TContentCoreSpecInfo *out_info)
{
	THTTPL1CacheEntry *entry;

	SLIM_ASSERT(in_pix != slim_pix_nil);
	SLIM_ASSERT(out_info != slim_nil);

	entry = TSpecList_LocateItem(&iself->fBase.fList, in_pix);
	TContentCoreSpec_GetCoreSpecInfo(entry->fCoreSpec, out_info);
	TSpecList_UnlocateItem(&iself->fBase.fList, in_pix);
}

static slim_pix
THTTPL1Cache_Find(THTTPL1Cache *iself, THTTPCacheKey *in_key)
{
	slim_pix pix;

	SLIM_ASSERT(iself != slim_nil);

	if (iself == slim_nil)
		return slim_pix_nil;

	THTTP_CACHE_DP(&iself->fBase, ("[L1] Find"));
	THTTP_CACHE_DP_URL(&iself->fBase, in_key->fURL);

	pix = slim_htcache_hash_find(&iself->fBase.fHash, in_key);
	if (pix == slim_pix_nil) {
		THTTP_CACHE_DP(&iself->fBase, ("[L1] \tNot Found"));
		return slim_pix_nil;
	}

	THTTP_CACHE_DP(&iself->fBase, ("[L1] \tFound"));
	return pix;
}

static void
THTTPL1Cache_Delete(THTTPL1Cache *iself, slim_pix in_pix)
{
	TSpecList *list;
	THTTPL1CacheEntry *entry;

	list = &iself->fBase.fList;

	slim_htcache_hash_remove(&iself->fBase.fHash, in_pix);

#ifdef SLIM_CONFIG_HTTP_CACHE_DEBUG
	entry = TSpecList_LockItem(&iself->fBase.fList, in_pix);
	THTTP_CACHE_DP(&iself->fBase, ("[L2] Delete"));
	THTTP_CACHE_DP_URL(&iself->fBase, entry->fBase.fBase.fKey.fURL);
	TSpecList_UnlockItem(&iself->fBase.fList, in_pix);
#endif

	entry = TSpecList_LocateItem(list, in_pix);
	iself->fTotalContentSize -= THTTPL1CacheEntry_ContentSize(entry);
	iself->fTotalSize -= THTTPL1CacheEntry_TotalSize(entry);
	SLIM_ASSERT(iself->fTotalContentSize >= 0);
	SLIM_ASSERT(iself->fTotalSize >= 0);
	SLIM_ASSERT(THTTPL1CacheEntry_Sticky(entry) == 0);
	if (THTTPL1CacheEntry_Sticky(entry) > 0) {
		iself->fTotalStickedContentSize -= THTTPL1CacheEntry_ContentSize(entry);
		iself->fTotalStickedSize -= THTTPL1CacheEntry_TotalSize(entry);
		SLIM_ASSERT(iself->fTotalStickedContentSize >= 0);
		SLIM_ASSERT(iself->fTotalStickedSize >= 0);
	}
	THTTPL1CacheEntry_Tidy(entry, slim_false); 	/* free allocated memory */
	TSpecList_UnlocateItem(list, in_pix);

	TSpecList_Remove(list, in_pix);

	THTTP_CACHE_NTFY(&iself->fBase, CACHE_NTFY_DEL, in_pix);
}

static slim_bool
THTTPL1Cache_Clear(THTTPL1Cache *iself, slim_bool in_all)
{
	TSpecList *list;
	slim_pix pix, next;
	THTTPL1CacheEntry *pEntry;
	slim_bool result = slim_false, remove;

	THTTP_CACHE_DP(&iself->fBase, ("[L1] Clear"));

	list = &iself->fBase.fList;
	pix = TSpecList_First(list);
	while (pix) {
		next = TSpecList_Next(list, pix);
		pEntry = TSpecList_LocateItem(list, pix);
		remove = in_all || (pEntry->fBase.fSticky == 0);
		TSpecList_UnlocateItem(list, pix);
		if (remove) {
			THTTPL1Cache_Delete(iself, pix);
			result = slim_true;
		}
		pix = next;
	}
	return result;
}

static void
THTTPL1Cache_End(THTTPL1Cache *iself)
{
	THTTP_CACHE_DP(&iself->fBase, ("[L1] End"));
	THTTPL1Cache_Clear(iself, slim_true /* delete all */);
}

slim_int
THTTPL1Cache_GetTotalSize(THTTPL1Cache *iself, slim_bool in_only_content, slim_bool in_only_sticky)
{
	if (in_only_content) {
		if (in_only_sticky)
			return iself->fTotalStickedContentSize;
		else
			return iself->fTotalContentSize;
	} else {
		if (in_only_sticky)
			return iself->fTotalStickedSize;
		else
			return iself->fTotalSize;
	}
}

static slim_int
THTTPL1Cache_GetEntrySize(THTTPL1Cache *iself, THTTPCacheKey *in_key, TContentCoreSpec in_core_spec, 
						  slim_int *out_entry_size, slim_int *out_info_size, slim_int *out_content_size)
{
	slim_int entry_size, info_size, content_size;
	entry_size = info_size = content_size = 0;

	SLIM_ASSERT(iself);
	SLIM_ASSERT(in_core_spec);
	entry_size = sizeof(THTTPL1CacheEntry);
	/* string length is not actually allocated memory size */
	if (in_key->fURL != slim_nil)
		info_size += slim_handle_size((slim_handle)in_key->fURL);
	if (in_key->fPostData != slim_nil)
		info_size += THTTPCacheKey_PostDataLen(in_key);
	if (TContentCoreSpec_Content(in_core_spec) != slim_nil)
		content_size += slim_vhandle_size(TContentCoreSpec_Content(in_core_spec));
	if (TContentCoreSpec_Header(in_core_spec) != slim_nil)
		info_size += slim_vhandle_size((slim_vhandle)TContentCoreSpec_Header(in_core_spec));
	if (TContentCoreSpec_ValidatorETag(in_core_spec) != slim_nil)
		info_size += slim_vhandle_size((slim_vhandle)TContentCoreSpec_ValidatorETag(in_core_spec));
	if (TContentCoreSpec_ValidatorDate(in_core_spec) != slim_nil)
		info_size += slim_vhandle_size((slim_vhandle)TContentCoreSpec_ValidatorDate(in_core_spec));

	if (out_entry_size)
		*out_entry_size = entry_size;
	if (out_info_size)
		*out_info_size = info_size;
	if (out_content_size)
		*out_content_size = content_size;
	return entry_size + info_size + content_size;
}

static slim_int
THTTPL1Cache_Read(THTTPL1Cache *iself, slim_pix in_pix, TContentCoreSpec *out_core_spec)
{
	TSpecList *list;
	THTTPL1CacheEntry *entry;

	SLIM_ASSERT(in_pix != slim_pix_nil);
	SLIM_ASSERT(out_core_spec != slim_nil);

	list = &iself->fBase.fList;

#ifdef SLIM_CONFIG_HTTP_CACHE_DEBUG
	entry = TSpecList_LockItem(&iself->fBase.fList, in_pix);
	THTTP_CACHE_DP(&iself->fBase, ("[L1] Read"));
	THTTP_CACHE_DP_URL(&iself->fBase, entry->fBase.fBase.fKey.fURL);
	TSpecList_UnlockItem(&iself->fBase.fList, in_pix);
#endif

	entry = TSpecList_LocateItem(list, in_pix);
	*out_core_spec = TContentCoreSpec_Copy(entry->fCoreSpec);	/* locate-safe */
	TSpecList_UnlocateItem(list, in_pix);

	/*
		DELETE ENTRY. 
		L1 entry should be moved (move to memory and delete from L1),
		L2 entry should be copied (copy to memory and still exist in L2)
	*/
	THTTPL1Cache_Delete(iself, in_pix);

	return SLIM_E_OK;
}

static slim_bool
THTTPL1Cache_WriteX(THTTPL1Cache *iself, THTTPCacheKey *in_key, TContentCoreSpec in_core_spec)
{
	TSpecList *list;
	THTTPL1CacheEntry entry;
	slim_pix pix;

	SLIM_ASSERT(in_core_spec != slim_nil);

	THTTP_CACHE_DP(&iself->fBase, ("[%s] \tL1Write", iself->fBase.fName));

	list = &iself->fBase.fList;

	/* allocate new entry as most recently used (insert at head of LRU list) */
	pix = TSpecList_Prepend(list, &entry);
	if (!pix)
		return slim_false;
	
	THTTPL1CacheEntry_Tidy(&entry, slim_true);

	if (!THTTPCacheKey_DeepCopy(&entry.fBase.fBase.fKey, in_key)) {
		TSpecList_Remove(list, pix);
		return slim_false;
	}

	/* check store header */
	if (!iself->fBase.fStoreHeader)
		TContentCoreSpec_SetHeader(in_core_spec, slim_nil);

	entry.fCoreSpec = TContentCoreSpec_Copy(in_core_spec);	/* never fail */

	/* calculate entry size */
	THTTPL1Cache_GetEntrySize(
		iself, in_key, in_core_spec, 
		&entry.fBase.fEntrySize, &entry.fBase.fInfoSize, &entry.fBase.fContentSize);

	iself->fTotalContentSize += THTTPL1CacheEntry_ContentSize(&entry);
	iself->fTotalSize += THTTPL1CacheEntry_TotalSize(&entry);
	SLIM_ASSERT(iself->fTotalContentSize >= 0);
	SLIM_ASSERT(iself->fTotalSize >= 0);

	/* over write entry data */
	slim_htcache_hash_insert(&iself->fBase.fHash, pix, &entry.fBase.fBase, slim_true);
	TSpecList_SetItem(list, pix, &entry);
	THTTP_CACHE_NTFY(&iself->fBase, CACHE_NTFY_ADD, pix);
	return slim_true;
}

static slim_int
THTTPL1Cache_Stick(THTTPL1Cache *iself, slim_pix in_pix, slim_int in_stick)
{
	slim_int sticky;
	TSpecList *list;
	THTTPL1CacheEntry *entry;

	SLIM_ASSERT(iself != slim_nil);
	SLIM_ASSERT(in_pix != slim_pix_nil);
	SLIM_ASSERT(SLIM_ABS(in_stick) == 1);

	list = &iself->fBase.fList;

	entry = TSpecList_LocateItem(list, in_pix);
	sticky = THTTPL1CacheEntry_Stick(entry, in_stick);
	SLIM_ASSERT(sticky == 0 || sticky == 1);
	if (in_stick == 1 && sticky == 1) {
		iself->fTotalStickedContentSize += THTTPL1CacheEntry_ContentSize(entry);
		iself->fTotalStickedSize += THTTPL1CacheEntry_TotalSize(entry);
		SLIM_ASSERT(iself->fTotalStickedContentSize >= 0);
		SLIM_ASSERT(iself->fTotalStickedSize >= 0);
	} else if (in_stick == -1 && sticky == 0) {
		iself->fTotalStickedContentSize -= THTTPL1CacheEntry_ContentSize(entry);
		iself->fTotalStickedSize -= THTTPL1CacheEntry_TotalSize(entry);
		SLIM_ASSERT(iself->fTotalStickedContentSize >= 0);
		SLIM_ASSERT(iself->fTotalStickedSize >= 0);
	}
	TSpecList_UnlocateItem(list, in_pix);

	return sticky;
}

static slim_pix
THTTPL1Cache_GetUnstickyLRU(THTTPL1Cache *iself)
{
	slim_pix pix;
	TSpecList *list;
	TListVisit visit;
	THTTPL1CacheEntry *entry;

	list = &iself->fBase.fList;
	if (TSpecList_BeginVisit(list, slim_pix_nil, &visit)) {
		entry = TSpecList_VisitLast(list, &visit);
		while (entry != slim_nil) {
			if (THTTPL1CacheEntry_Sticky(entry) <= 0 && 
				!THTTPL1CacheEntry_IsDoNotPurge(entry)) {
				THTTP_CACHE_DP(&iself->fBase, ("[%s] \tGetUnstickyLRU", iself->fBase.fName));
				THTTP_CACHE_DP_URL(&iself->fBase, THTTPL1CacheEntry_URL(entry));
				pix = TListVisit_CurrentPix(&visit);
				TSpecList_EndVisit(list, &visit);
				return pix;
			}
			entry = TSpecList_VisitPrev(list, &visit);
		}
		TSpecList_EndVisit(list, &visit);
	}

	THTTP_CACHE_DP(&iself->fBase, ("[%s] \tNotFound", iself->fBase.fName));
	return slim_pix_nil;
}

static slim_bool
THTTPL1Cache_PurgeByExpires(THTTPL1Cache *iself)
{
	slim_pix pix, next;
	TSpecList *list;
	slim_int expire_type;
	slim_time expires, time;
	slim_bool purge, time_avail;
	THTTPL1CacheEntry *entry;
	TContentCoreSpec core_spec;

	SLIM_ASSERT(iself != slim_nil);
	if (iself == slim_nil)
		return slim_false;

	THTTP_CACHE_DP(&iself->fBase, ("[%s] PurgeByExpires", iself->fBase.fName));

	list = &iself->fBase.fList;

	pix = TSpecList_First(list);
	if (pix == slim_pix_nil)
		return slim_true;

	time_avail = slim_time_currenttime(&time);

	do {
		next = TSpecList_Next(list, pix);
		entry = TSpecList_LocateItem(list, pix);
		core_spec = THTTPL1CacheEntry_CoreSpec(entry);
		TContentCoreSpec_Expires(core_spec, &expire_type, &expires);
		if (THTTPL1CacheEntry_IsDoNotPurge(entry)) {
			purge = slim_false;
		} else if (THTTPL1CacheEntry_Sticky(entry) > 0) {
			purge = slim_false;
		} else if (expire_type != SLIM_CONTENT_EXPIRE_VALID) {
			purge = slim_false;
		} else if (!time_avail || slim_time_cmp_less_than(&expires, &time)) {
			purge = slim_true;
		} else {
			purge = slim_false;
		}
		if (purge)
			TContentCoreSpec_SetExpired(core_spec, slim_true);
		TSpecList_UnlocateItem(list, pix);
		pix = next;
	} while (pix != slim_pix_nil);

	return slim_true;
}

static slim_bool
THTTPL1Cache_PurgeByEntries(THTTPL1Cache *iself)
{
	slim_pix pix;
	TSpecList *list;

	SLIM_ASSERT(iself != slim_nil);

	if (iself == slim_nil)
		return slim_false;

	THTTP_CACHE_DP(&iself->fBase, ("[%s] PurgeByEntries", iself->fBase.fName));

	if (iself->fBase.fLimitEntries < 0)
		return slim_true;	/* negative value means unlimited */

	list = &iself->fBase.fList;

	while (TSpecList_Length(list) > iself->fBase.fLimitEntries) {
		pix = THTTPL1Cache_GetUnstickyLRU(iself);
		if (pix == slim_pix_nil)
			return slim_false;
		THTTPL1Cache_Delete(iself, pix);
	}

	return slim_true;
}

static slim_bool
THTTPL1Cache_PurgeBySize(THTTPL1Cache *iself, slim_int in_total_size, slim_int in_total_content_size)
{
	slim_pix pix;

	if (iself == slim_nil)
		return slim_false;

	while (iself->fTotalSize > in_total_size) {
		pix = THTTPL1Cache_GetUnstickyLRU(iself);
		if (pix == slim_pix_nil)
			return slim_false;
		THTTPL1Cache_Delete(iself, pix);
	}

	while (iself->fTotalContentSize > in_total_content_size) {
		pix = THTTPL1Cache_GetUnstickyLRU(iself);
		if (pix == slim_pix_nil)
			return slim_false;
		THTTPL1Cache_Delete(iself, pix);
	}

	return slim_true;
}

static slim_bool
THTTPL1Cache_Write(THTTPL1Cache *iself, THTTPCacheKey *in_key, TContentCoreSpec in_core_spec)
{
	slim_pix pix;
	slim_int total_size, content_size, unsticky_avail_total_size, unsticky_avail_content_size;
	slim_bool result, sticked;
	THTTPL1CacheEntry *entry;

	SLIM_ASSERT(in_core_spec != slim_nil);

	if (iself->fBase.fLimitEntries == 0) {
		SLIM_ASSERT(TSpecList_Length(&iself->fBase.fList) == 0);
		return slim_false;
	}

	THTTPL1Cache_PurgeByExpires(iself);

	/* content is nil or content type is uncertain, do not cache it */
	if (in_core_spec == slim_nil ||
		TContentCoreSpec_Content(in_core_spec) == slim_nil ||
		TContentCoreSpec_ContentType(in_core_spec) == SLIM_MIME_UNCERTAIN)
		return slim_false;

	THTTP_CACHE_DP(&iself->fBase, ("[L1] Write"));
	THTTP_CACHE_DP_URL(&iself->fBase, in_key->fURL);
	THTTP_CACHE_DP(&iself->fBase, ("[L1] \ttry to delete same URL entry to overwrite"));

	pix = THTTPL1Cache_Find(iself, in_key);
	if (pix != slim_pix_nil) {
		entry = TSpecList_LocateItem(&iself->fBase.fList, pix);
		sticked = (THTTPL1CacheEntry_Sticky(entry) > 0 ? slim_true : slim_false);
		TSpecList_UnlocateItem(&iself->fBase.fList, pix);
		if (!sticked) {
			THTTPL1Cache_Delete(iself, pix);
			pix = slim_pix_nil;
		}
	}

	if (pix != slim_pix_nil || TContentCoreSpec_IsDeleteASAP(in_core_spec))
		return slim_false;

	total_size = THTTPL1Cache_GetEntrySize(iself, in_key, in_core_spec, slim_nil, slim_nil, &content_size);
	unsticky_avail_total_size = iself->fBase.fLimitTotalSize
		- THTTPL1Cache_GetTotalSize(iself, slim_false /*with info*/, slim_true);
	unsticky_avail_content_size = iself->fBase.fLimitContentSize
		- THTTPL1Cache_GetTotalSize(iself, slim_true /*content*/, slim_true);

	if ((unsticky_avail_total_size >= total_size) && (unsticky_avail_content_size >= content_size)) {
		/* this level cache is big enough to Write entry, Write entry in this level */
		THTTP_CACHE_DP(&iself->fBase, ("[L1] \tpurge LRU entry to make enough space"));
		THTTPL1Cache_PurgeBySize(iself, iself->fBase.fLimitTotalSize - total_size, iself->fBase.fLimitContentSize - content_size);
		/* strore entry as most recently used */
#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
		if(!gInMemCrisisHandling)
		{
#endif /* STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP */
		result = THTTPL1Cache_WriteX(iself, in_key, in_core_spec);
#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
		}
		else
		{
			result = slim_false;
		}
#endif /* STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP */
		SLIM_ASSERT(iself->fBase.fLimitTotalSize >= THTTPL1Cache_GetTotalSize(iself, slim_false, slim_false));
		SLIM_ASSERT(iself->fBase.fLimitContentSize >= THTTPL1Cache_GetTotalSize(iself, slim_true, slim_false));
	} else {
		/* no space */
		THTTP_CACHE_DP(&iself->fBase, ("[L1] \tNo space in cache, dispose it"));
		result = slim_false;
	}

	/* check entry count */
	THTTPL1Cache_PurgeByEntries(iself);
	SLIM_ASSERT(TSpecList_Length(&iself->fBase.fList) <= iself->fBase.fLimitEntries);

	return result;
}

static slim_bool
THTTPL1Cache_Initialize(THTTPL1Cache *iself, slim_int in_limit_entries, slim_int in_limit_total_size,
						slim_int in_limit_content_size)
{
	slim_bool succeed;

	SLIM_ASSERT(iself != slim_nil);

	succeed = THTTPCache_BaseInitialize(&iself->fBase, sizeof(THTTPL1CacheEntry),
		in_limit_entries, in_limit_total_size, in_limit_content_size);
	if (!succeed)
		return slim_false;

#ifdef SLIM_CONFIG_HTTP_CACHE_DEBUG
	iself->fBase.fName = SLIM_T("L1");
#endif /* SLIM_CONFIG_HTTP_CACHE_DEBUG */

	return slim_true;
}

static void
THTTPL1Cache_Finalize(THTTPL1Cache *iself)
{
	SLIM_ASSERT(iself);
	THTTPCache_BaseFinalize(&iself->fBase);
}


/*=============
	L2 Cache
 =============*/
#ifdef SLIM_CONFIG_USE_L2CACHE

/*-----------------------
	FAT File Signature
 -----------------------*/

#ifndef SLIM_CONFIG_CRYPT_USE_MD5
#error "Please define SLIM_CONFIG_CRYPT_USE_MD5"
#else
/* leading magic bytes -- version 2.0 */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_L2Cache_Magic[] = {0xff, 0xff, 0xff, 0xff, 0x00, 0x02, 0x00, 0x00};
#define SLIM_L2CACHE_HEADER_SIZE	(sizeof(cSlim_L2Cache_Magic) + SLIM_CRYPT_MD5_DIGESTSIZE)
#endif /* SLIM_CONFIG_CRYPT_USE_MD5 */


/*----------------------
	THTTPL2CacheEntry
 ----------------------*/

enum {
	SLIM_L2CENTRY_TIDY_NEW,
	SLIM_L2CENTRY_TIDY_DO_NOT_DELETE_FILE,
	SLIM_L2CENTRY_TIDY_DELETE_HISTORY_ONLY_FILE,
	SLIM_L2CENTRY_TIDY_DELETE_FILE
};

static void
THTTPL2CacheEntry_Tidy(THTTPL2CacheEntry *iself, THTTPL2Cache *in_l2cache, slim_int in_tidy)
{
	slim_bool tidy_new, delete_file;

	tidy_new = (in_tidy == SLIM_L2CENTRY_TIDY_NEW ? slim_true : slim_false);

	THTTPLxCacheEntry_Tidy(&iself->fBase, tidy_new);

	if (!tidy_new) {
		if (iself->fFileName != slim_nil) {
			switch (in_tidy) {
			case SLIM_L2CENTRY_TIDY_DO_NOT_DELETE_FILE:
				delete_file = slim_false;
				break;
			case SLIM_L2CENTRY_TIDY_DELETE_HISTORY_ONLY_FILE:
				delete_file = THTTPCacheInfo_IsHistoryOnly(&iself->fInfo) ||
							  THTTPCacheInfo_IsExpired(&iself->fInfo);
				break;
			case SLIM_L2CENTRY_TIDY_DELETE_FILE:
				delete_file = slim_true;
				break;
			default:
				SLIM_ASSERT(slim_false);
				delete_file = slim_true;
			}
			if (delete_file) {
				slim_char *s;
				s = TString_Lock(iself->fFileName);
				/* ignore file delete error */
				SLIM_LOG_FUNCENTER(L2CacheFile, Delete, 0, ("%s", s));
				(*in_l2cache->fFileDeleteProc)(s);
				SLIM_LOG_FUNCEXIT((""));
				TString_Unlock(iself->fFileName);
			}
			TString_Delete(iself->fFileName);
		}
	}

	THTTPCacheInfo_Tidy(&iself->fInfo, tidy_new);
	iself->fFileName = slim_nil;
	iself->fCacheEntryNo = -1;
}

static void
THTTPL2CacheEntry_UpdateInfo(THTTPL2CacheEntry *iself, TContentCoreSpec in_core_spec)
{
	THTTPCacheInfo *info;
	slim_time expires;
	slim_int expire_type;

	info = &iself->fInfo;

	THTTPCacheInfo_SetContentType(info, TContentCoreSpec_ContentType(in_core_spec));

	TContentCoreSpec_Expires(in_core_spec, &expire_type, &expires);

	if (expire_type != SLIM_CONTENT_EXPIRE_NONE) {
		THTTPCacheInfo_SetExpires(info, &expires);
		THTTPCacheInfo_SetExpireType(info, expire_type);
	}

	THTTPCacheInfo_SetViaProxy(info, TContentCoreSpec_IsViaProxy(in_core_spec));
	if (THTTPCacheInfo_IsPartial(info))
		THTTPCacheInfo_SetPartial(info, TContentCoreSpec_IsPartial(in_core_spec));
	if (TContentCoreSpec_IsHistoryOnly(in_core_spec))
		THTTPCacheInfo_SetHistoryOnly(info, slim_true);
	if (TContentCoreSpec_IsMemoryOnly(in_core_spec))
		THTTPCacheInfo_SetMemoryOnly(info, slim_true);
	if (TContentCoreSpec_IsForwardLock(in_core_spec))
		THTTPCacheInfo_SetForwardLock(info, slim_true);
}

#define THTTPL2CacheEntry_URL(iself)				(THTTPLxCacheEntry_URL(&(iself)->fBase))
#define THTTPL2CacheEntry_Method(iself)				(THTTPLxCacheEntry_Method(&(iself)->fBase))
#define THTTPL2CacheEntry_PostData(iself)			(THTTPLxCacheEntry_PostData(&(iself)->fBase))
#define THTTPL2CacheEntry_URLLen(iself)				(THTTPLxCacheEntry_URLLen(&(iself)->fBase))
#define THTTPL2CacheEntry_PostDataLen(iself)		(THTTPLxCacheEntry_PostDataLen(&(iself)->fBase))
#define THTTPL2CacheEntry_EntrySize(iself)			(THTTPLxCacheEntry_EntrySize(&(iself)->fBase))
#define THTTPL2CacheEntry_InfoSize(iself)			(THTTPLxCacheEntry_InfoSize(&(iself)->fBase))
#define THTTPL2CacheEntry_ContentSize(iself)		(THTTPLxCacheEntry_ContentSize(&(iself)->fBase))
#define THTTPL2CacheEntry_Sticky(iself)				(THTTPLxCacheEntry_Sticky(&(iself)->fBase))
#define THTTPL2CacheEntry_Stick(iself, stick)		(THTTPLxCacheEntry_Stick(&(iself)->fBase, stick))

#define THTTPL2CacheEntry_IsDoNotPurge(iself)		(THTTPLxCacheEntry_IsDoNotPurge(&(iself)->fBase))
#define THTTPL2CacheEntry_SetDoNotPurge(iself, set)	(THTTPLxCacheEntry_SetDoNotPurge(&(iself)->fBase, set))

#define THTTPL2CacheEntry_Info(iself)				(&(iself)->fInfo)

#define THTTPL2CacheEntry_FileSize(iself, unit) \
	(SLIM_ROUNDUP(THTTPL2CacheEntry_InfoSize(iself) + THTTPL2CacheEntry_ContentSize(iself), unit))


/*-----------------
	THTTPL2Cache
 -----------------*/

static void
THTTPL2Cache_GetInfo(THTTPL2Cache *iself, slim_pix in_pix, TContentCoreSpecInfo *out_info)
{
	THTTPL2CacheEntry *entry;

	SLIM_ASSERT(in_pix != slim_pix_nil);
	SLIM_ASSERT(out_info != slim_nil);

	entry = TSpecList_LocateItem(&iself->fBase.fList, in_pix);
	*out_info = entry->fInfo.fBase;	/* shallow-copy */
	TSpecList_UnlocateItem(&iself->fBase.fList, in_pix);
}

static slim_int
THTTPL2Cache_GetEntrySizeByInfo(THTTPL2Cache *iself, THTTPCacheKey *in_key, THTTPCacheInfo *in_info, 
								slim_int *out_entry_size, slim_int *out_info_size, slim_int *out_content_size)
{
	slim_int d;
	slim_int entry_size, info_size, content_size;

	SLIM_ASSERT(iself != slim_nil);
	SLIM_ASSERT(in_key != slim_nil);
	SLIM_ASSERT(in_info != slim_nil);

	if (iself->fStart) {
		/* calculate entry size */
		entry_size = SLIM_ROUNDUP(
						4 * 20 + 
						THTTPCacheKey_URLLen(in_key) + 
						THTTPCacheKey_PostDataLen(in_key) + 
						THTTPCacheInfo_ValidatorETagLength(in_info) + 
						THTTPCacheInfo_ValidatorDateLength(in_info) + 
						iself->fFileNameLength, SLIM_CONFIG_CC_STRUCTALIGN);
		info_size = THTTPCacheInfo_HeaderLength(in_info) + THTTPCacheInfo_CertListSize(in_info);
		content_size = THTTPCacheInfo_ContentLength(in_info);
	} else {
		entry_size = info_size = content_size = 0;
	}

	if (out_entry_size)
		*out_entry_size = entry_size;
	if (out_info_size)
		*out_info_size = info_size;
	if (out_content_size)
		*out_content_size = content_size;

	if (iself->fTotalEntrySize > 0) {
		d = SLIM_ROUNDUP(iself->fTotalEntrySize + SLIM_L2CACHE_HEADER_SIZE + entry_size, iself->fRoundUpUnit)
			- SLIM_ROUNDUP(iself->fTotalEntrySize + SLIM_L2CACHE_HEADER_SIZE, iself->fRoundUpUnit);
	} else {
		d = SLIM_ROUNDUP(iself->fTotalEntrySize + SLIM_L2CACHE_HEADER_SIZE + entry_size, iself->fRoundUpUnit);
	}

	return d + SLIM_ROUNDUP(info_size + content_size, iself->fRoundUpUnit);
}

static void
THTTPL2Cache_SerializeFAT(THTTPL2Cache *iself, slim_byte *out_buf, slim_int in_len)
{
	slim_byte *p, *s;
	TSpecList *list;
	TListVisit visit;
	THTTPL2CacheEntry *entry;
	THTTPCacheKey *key;
	THTTPCacheInfo *info;
	iTPostData *ipost;

	slim_int etag_len, date_len;
	slim_int record_len, url_len, post_data_len, fname_len;
	slim_bool partial, via_proxy;

	list = &iself->fBase.fList;

	if (!TSpecList_BeginVisit(list, slim_pix_nil, &visit))
		return;

	entry = TSpecList_VisitFirst(list, &visit);
	while (entry != slim_nil) {
		info = &entry->fInfo;
		key = &entry->fBase.fBase.fKey;
		if (THTTPCacheInfo_IsHistoryOnly(info) || THTTPCacheInfo_IsExpired(info)
			|| (key->fPostData && TPostData_HasFile(key->fPostData)))
			goto next;

		p = out_buf;

		record_len = THTTPL2CacheEntry_EntrySize(entry);
		url_len = THTTPL2CacheEntry_URLLen(entry);
		post_data_len = THTTPL2CacheEntry_PostDataLen(entry);
		etag_len = THTTPCacheInfo_ValidatorETagLength(info);
		date_len = THTTPCacheInfo_ValidatorDateLength(info);
		fname_len = TString_Length(entry->fFileName);
		partial = THTTPCacheInfo_IsPartial(info);
		via_proxy = THTTPCacheInfo_IsViaProxy(info);

		/* int, bool fields */
		SLIM_POKE_32_NE_UA(p, record_len);					p += 4;
		SLIM_POKE_32_NE_UA(p, key->fMethod);				p += 4;
		SLIM_POKE_32_NE_UA(p, info->fBase.fTime.day);		p += 4;
		SLIM_POKE_32_NE_UA(p, info->fBase.fTime.msec);		p += 4;
		SLIM_POKE_32_NE_UA(p, info->fBase.fContentLength);	p += 4;
		SLIM_POKE_32_NE_UA(p, info->fBase.fOriginLength);	p += 4;
		SLIM_POKE_32_NE_UA(p, info->fHeaderLength);			p += 4;
		SLIM_POKE_32_NE_UA(p, info->fContentType);			p += 4;
		SLIM_POKE_32_NE_UA(p, partial);						p += 4;
		SLIM_POKE_32_NE_UA(p, via_proxy);					p += 4;
		SLIM_POKE_32_NE_UA(p, info->fBase.fExpires.day);	p += 4;
		SLIM_POKE_32_NE_UA(p, info->fBase.fExpires.msec);	p += 4;
		SLIM_POKE_32_NE_UA(p, info->fBase.fExpireType);		p += 4;
		SLIM_POKE_32_NE_UA(p, entry->fCacheEntryNo);		p += 4;
		SLIM_POKE_32_NE_UA(p, url_len); 					p += 4;
		SLIM_POKE_32_NE_UA(p, post_data_len); 				p += 4;
		SLIM_POKE_32_NE_UA(p, etag_len);				 	p += 4;
		SLIM_POKE_32_NE_UA(p, date_len);					p += 4;
		SLIM_POKE_32_NE_UA(p, fname_len); 					p += 4;
		SLIM_POKE_32_NE_UA(p, info->fCertListSize);			p += 4;

		/* TURLString fBase.fURL */
		s = (slim_byte *)TURLString_Locate(key->fURL);
		slim_memcpy(p, s, url_len);
		TURLString_Unlocate(key->fURL);
		p += url_len;

		/* TPostData fPostData */
		if (key->fPostData != slim_nil) {
			ipost = TPostData_Locate(key->fPostData);
			SLIM_POKE_32_NE_UA(p, ipost->fFlag);
			p += 4;
			SLIM_POKE_32_NE_UA(p, ipost->fEncoding);
			p += 4;
			SLIM_POKE_32_NE_UA(p, ipost->fDataSize);
			p += 4;
			
			s = (slim_byte *)slim_vhandle_locate(ipost->fData);
			slim_memcpy(p, s, ipost->fDataSize);
			p += ipost->fDataSize;
			slim_vhandle_unlocate(ipost->fData);
			TPostData_Unlocate(key->fPostData);
		}

		/* TString fValidatorETag */
		if (info->fBase.fValidatorETag) {
			s = (slim_byte *)TString_Locate(info->fBase.fValidatorETag);
			slim_memcpy(p, s, etag_len);
			TString_Unlocate(info->fBase.fValidatorETag);
			p += etag_len;
		}

		/* TString fValidatorDate */
		if (info->fBase.fValidatorDate) {
			s = (slim_byte *)TString_Locate(info->fBase.fValidatorDate);
			slim_memcpy(p, s, date_len);
			TString_Unlocate(info->fBase.fValidatorDate);
			p += date_len;
		}

		/* TString fFileName */
		s = (slim_byte *)TString_Locate(entry->fFileName);
		slim_memcpy(p, s, fname_len);
		TString_Unlocate(entry->fFileName);
		p += fname_len;

		out_buf += record_len;

	next:
		entry = TSpecList_VisitNext(list, &visit);
	}

	TSpecList_EndVisit(list, &visit);
}

static slim_int
THTTPL2Cache_DeserializeFAT(THTTPL2Cache *iself, slim_byte *in_buf, slim_int in_len)
{
	slim_pix pix;
	slim_int err;
	slim_int remain;
	slim_byte *p, *tmp_p;
	slim_int record_len, url_len;
	slim_int post_data_len, etag_len;
	slim_int date_len, fname_len, len;
	slim_bool partial, via_proxy;
	TSpecList *list;
	THTTPL2CacheEntry entry;
	THTTPCacheKey *key;
	THTTPCacheInfo *info;
	iTPostData *ipost;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&entry, 0, sizeof(THTTPL2CacheEntry));
#endif

	err = SLIM_E_NOMEM;

	list = &iself->fBase.fList;
	key = &entry.fBase.fBase.fKey;
	info = &entry.fInfo;

	for (; in_len > 0; in_buf += record_len, in_len -= record_len) {
		THTTPL2CacheEntry_Tidy(&entry, iself, SLIM_L2CENTRY_TIDY_NEW);

		pix = TSpecList_Append(list, &entry);
		if (pix == slim_pix_nil)
			goto failure;

		if (in_len < 4 * 20) {
			err = SLIM_E_GENERIC;
			goto failure;
		}

		p = in_buf;

		record_len					= SLIM_PEEK_32_NE_UA(p);	p += 4;
		key->fMethod				= SLIM_PEEK_32_NE_UA(p);	p += 4;
		info->fBase.fTime.day 		= SLIM_PEEK_32_NE_UA(p);	p += 4;
		info->fBase.fTime.msec 		= SLIM_PEEK_32_NE_UA(p);	p += 4;
		info->fBase.fContentLength 	= SLIM_PEEK_32_NE_UA(p);	p += 4;
		info->fBase.fOriginLength 	= SLIM_PEEK_32_NE_UA(p);	p += 4;
		info->fHeaderLength			= SLIM_PEEK_32_NE_UA(p);	p += 4;
		info->fContentType			= SLIM_PEEK_32_NE_UA(p);	p += 4;
		partial						= SLIM_PEEK_32_NE_UA(p);	p += 4;
		via_proxy					= SLIM_PEEK_32_NE_UA(p);	p += 4;
		info->fBase.fExpires.day 	= SLIM_PEEK_32_NE_UA(p);	p += 4;
		info->fBase.fExpires.msec	= SLIM_PEEK_32_NE_UA(p);	p += 4;
		info->fBase.fExpireType 	= SLIM_PEEK_32_NE_UA(p);	p += 4;
		entry.fCacheEntryNo			= SLIM_PEEK_32_NE_UA(p);	p += 4;
		url_len 					= SLIM_PEEK_32_NE_UA(p);	p += 4;
		post_data_len				= SLIM_PEEK_32_NE_UA(p);	p += 4;
		etag_len 					= SLIM_PEEK_32_NE_UA(p);	p += 4;
		date_len 					= SLIM_PEEK_32_NE_UA(p);	p += 4;
		fname_len 					= SLIM_PEEK_32_NE_UA(p);	p += 4;
		info->fCertListSize			= SLIM_PEEK_32_NE_UA(p);	p += 4;

		if (record_len < 0 || in_len < record_len || 
			url_len < 0 || post_data_len < 0 || etag_len < 0 || date_len < 0 || fname_len < 0 ||
			info->fBase.fContentLength < 0 || info->fHeaderLength < 0 || info->fCertListSize < 0) {
			err = SLIM_E_GENERIC;
			goto failure;
		}

		len = 20 * 4 + url_len + post_data_len + etag_len + date_len + fname_len;
		if (record_len != SLIM_ROUNDUP(len, SLIM_CONFIG_CC_STRUCTALIGN)) {
			err = SLIM_E_GENERIC;
			goto failure;
		}

		remain = record_len - 20 * 4;

		if (remain < url_len) {
			err = SLIM_E_GENERIC;
			goto failure;
		}
		SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
		key->fURL = URLString_NewSS(p, url_len);
		SLIM_FROM_POP();
		if (key->fURL == slim_nil)
			goto failure;
		SLIM_SS_FORWARD(p, remain, url_len);

		if (remain < post_data_len) {
			err = SLIM_E_GENERIC;
			goto failure;
		}
		if (post_data_len > 0) {
			SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
			key->fPostData = (TPostData)slim_handle_alloc(sizeof(iTPostData));
			if (key->fPostData) {
				ipost = TPostData_Locate(key->fPostData);
				ipost->fFlag = SLIM_PEEK_32_NE_UA(p);
				p += 4;
				ipost->fEncoding = SLIM_PEEK_32_NE_UA(p);
				p += 4;
				ipost->fDataSize = SLIM_PEEK_32_NE_UA(p);
				p += 4;
				ipost->fRefCount = 1;
				ipost->fFetchSpecialFileProc = slim_nil;
				ipost->fDeleteSpecialFileProc = slim_nil;
				TPostData_Unlocate(key->fPostData);
			}
			SLIM_FROM_POP();
			if (key->fPostData == slim_nil)
				goto failure;

			SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
			ipost = TPostData_Lock(key->fPostData);
			ipost->fData = slim_vhandle_alloc(ipost->fDataSize);
			tmp_p = (slim_byte *)ipost->fData;
			if (ipost->fData) {
				slim_memcpy(slim_vhandle_locate(ipost->fData), p, ipost->fDataSize);
				slim_vhandle_unlocate(ipost->fData);
				SLIM_SS_FORWARD(p, remain, ipost->fDataSize);
			}
			TPostData_Unlock(key->fPostData);
			SLIM_FROM_POP();
			if (tmp_p == slim_nil)
				goto failure;
		}

		if (remain < etag_len) {
			err = SLIM_E_GENERIC;
			goto failure;
		}
		if (etag_len > 0) {
			SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
			info->fBase.fValidatorETag = String_NewSS(p, etag_len);
			SLIM_FROM_POP();
			if (info->fBase.fValidatorETag == slim_nil)
				goto failure;
			SLIM_SS_FORWARD(p, remain, etag_len);
		}

		if (remain < date_len) {
			err = SLIM_E_GENERIC;
			goto failure;
		}
		if (date_len > 0) {
			SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
			info->fBase.fValidatorDate = String_NewSS(p, date_len);
			SLIM_FROM_POP();
			if (info->fBase.fValidatorDate == slim_nil)
				goto failure;
			SLIM_SS_FORWARD(p, remain, date_len);
		}

		if (remain < fname_len) {
			err = SLIM_E_GENERIC;
			goto failure;
		}
		SLIM_ASSERT(fname_len > 0);
		SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
		entry.fFileName = String_NewSS(p, fname_len);
		SLIM_FROM_POP();
		if (entry.fFileName == slim_nil)
			goto failure;
		SLIM_SS_FORWARD(p, remain, fname_len);

		THTTPCacheInfo_SetPartial(info, partial);
		THTTPCacheInfo_SetViaProxy(info, via_proxy);

		/* calculate entry size */
		THTTPL2Cache_GetEntrySizeByInfo(
			iself, key, info, 
			&entry.fBase.fEntrySize, &entry.fBase.fInfoSize, &entry.fBase.fContentSize);

		iself->fTotalEntrySize += THTTPL2CacheEntry_EntrySize(&entry);
		iself->fTotalContentSize += THTTPL2CacheEntry_ContentSize(&entry);
		iself->fTotalFileSize += THTTPL2CacheEntry_FileSize(&entry, iself->fRoundUpUnit);
		SLIM_ASSERT(iself->fTotalEntrySize >= 0);
		SLIM_ASSERT(iself->fTotalContentSize >= 0);
		SLIM_ASSERT(iself->fTotalFileSize >= 0);

		/* over write cache entry */
		slim_htcache_hash_insert(&iself->fBase.fHash, pix, &entry.fBase.fBase, slim_true);
		TSpecList_SetItem(list, pix, &entry);
		THTTP_CACHE_NTFY(&iself->fBase, CACHE_NTFY_ADD, pix);
	}

	return SLIM_E_OK;

failure:
	if (pix != slim_pix_nil)
		TSpecList_Remove(list, pix);
	THTTPL2CacheEntry_Tidy(&entry, iself, SLIM_L2CENTRY_TIDY_DO_NOT_DELETE_FILE);

	return err;
}

static void
THTTPL2Cache_WriteDigest(THTTPL2Cache *iself, slim_byte *in_buf, slim_int in_len, slim_byte *out_buf)
{
	TMD5 ctx;
	slim_byte digest[SLIM_CRYPT_MD5_DIGESTSIZE];

	TMD5_Initialize(&ctx);
	TMD5_Update(&ctx, in_buf, in_len);
	TMD5_Finalize(&ctx, digest);

	slim_memcpy(out_buf, (void *)cSlim_L2Cache_Magic, sizeof(cSlim_L2Cache_Magic));
	slim_memcpy(out_buf + sizeof(cSlim_L2Cache_Magic), digest, SLIM_CRYPT_MD5_DIGESTSIZE);
}

static slim_int
THTTPL2Cache_VerifyDigest(THTTPL2Cache *iself, slim_byte *in_buf, slim_int in_len, slim_int *out_version)
{
	TMD5 ctx;
	slim_byte digest[SLIM_CRYPT_MD5_DIGESTSIZE];

	SLIM_ASSERT(in_len >= 0);

	*out_version = 1;

	if (in_len < SLIM_L2CACHE_HEADER_SIZE ||
		slim_memcmp(in_buf, (void *)cSlim_L2Cache_Magic, sizeof(cSlim_L2Cache_Magic)) != 0)
		return SLIM_E_GENERIC;

	*out_version = 2;

	TMD5_Initialize(&ctx);
	TMD5_Update(&ctx, in_buf + SLIM_L2CACHE_HEADER_SIZE, in_len - SLIM_L2CACHE_HEADER_SIZE);
	TMD5_Finalize(&ctx, digest);

	return (slim_memcmp(in_buf + sizeof(cSlim_L2Cache_Magic), digest, SLIM_CRYPT_MD5_DIGESTSIZE) == 0 ? SLIM_E_OK : SLIM_E_GENERIC);
}

static slim_int
THTTPL2Cache_WriteFATFile(THTTPL2Cache *iself, slim_byte *in_buf, slim_int in_len)
{
	slim_int fd;
	slim_int nwritten;
	slim_char *fat_name;

	if (iself->fFatName == slim_nil)
		return SLIM_E_OK;

	/* write to file (total_len == 0, create 0 length file) */
	fat_name = TString_Lock(iself->fFatName);
	SLIM_LOG_FUNCENTER(L2CacheFile, Open, 0, ("writeopen %s", fat_name));
	fd = (*iself->fFileOpenProc)(fat_name, SLIM_STREAM_WRITE | SLIM_STREAM_TRUNCATE | SLIM_STREAM_CREATE);
	SLIM_LOG_FUNCEXIT(("ret=%d", fd));
	TString_Unlock(iself->fFatName);
	if (fd == -1)
		return SLIM_E_GENERIC;

	for (; in_len > 0; in_buf += nwritten, in_len -= nwritten) {
		SLIM_LOG_FUNCENTER(L2CacheFile, Write, fd, ("size=%d", in_len));
		nwritten = (*iself->fFileWriteProc)(fd, in_buf, in_len);
		SLIM_LOG_FUNCEXIT(("ret=%d", nwritten));
		if (nwritten <= 0)
			break;
	}

	SLIM_LOG_FUNCENTER(L2CacheFile, Close, fd, (""));
	(*iself->fFileCloseProc)(fd);
	SLIM_LOG_FUNCEXIT((""));

	if (in_len > 0) {
		/* write error, delete all cache files (for safety) */
		SLIM_ASSERT(slim_false);
		SLIM_ASSERT(iself->fFileDeleteAllProc != slim_nil);
		SLIM_LOG_FUNCENTER(L2CacheFile, DeleteAll, iself, (""));
		(*iself->fFileDeleteAllProc)(iself);
		SLIM_LOG_FUNCEXIT((""));
		return SLIM_E_GENERIC;
	}

	return SLIM_E_OK;
}

static slim_int
THTTPL2Cache_ReadFATFile(THTTPL2Cache *iself, slim_vhandle *out_hdl, slim_int *out_len)
{
	slim_int fd;
	slim_int err;
	slim_int len;
	slim_int nread;
	slim_byte *buf;
	slim_char *fat_name;
	slim_vhandle hdl;

	SLIM_ASSERT(out_hdl != slim_nil);
	SLIM_ASSERT(out_len != slim_nil);

	SLIM_INT_UNINITIALIZE(err);

	*out_hdl = slim_nil;
	*out_len = 0;

	if (iself->fFatName == slim_nil)
		return SLIM_E_OK;

	fat_name = TString_Lock(iself->fFatName);
	SLIM_LOG_FUNCENTER(L2CacheFile, Open, 0, ("readopen %s", fat_name));
	fd = (*iself->fFileOpenProc)(fat_name, SLIM_STREAM_READ);
	SLIM_LOG_FUNCEXIT(("ret=%d", fd));
	TString_Unlock(iself->fFatName);
	if (fd == -1)
		return SLIM_E_NOTFOUND;	/* if file does not exist, skip fat file processing */

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
	hdl = slim_vhandle_alloc(SLIM_HTTP_L2CACHE_RWCHUNK);
	SLIM_FROM_POP();
	if (hdl == slim_nil) {
		err = SLIM_E_NOMEM;
		goto failure;
	}

	len = 0;

	for (;;) {
		buf = slim_vhandle_locate(hdl);
		SLIM_LOG_FUNCENTER(L2CacheFile, Read, fd, ("size=%d", slim_vhandle_size(hdl) - len));
		nread = (*iself->fFileReadProc)(fd, buf + len, slim_vhandle_size(hdl) - len);
		SLIM_LOG_FUNCEXIT(("ret=%d", nread));
		slim_vhandle_unlocate(hdl);
		if (nread < 0) {
			err = SLIM_E_GENERIC;
			goto failure;
		} else if (nread == 0) {
			break;
		}
		len += nread;
		if (!slim_vhandle_realloc(hdl, len + SLIM_HTTP_L2CACHE_RWCHUNK)) {
			err = SLIM_E_NOMEM;
			goto failure;
		}
	}

	slim_vhandle_realloc(hdl, len);

	SLIM_LOG_FUNCENTER(L2CacheFile, Close, fd, (""));
	(*iself->fFileCloseProc)(fd);
	SLIM_LOG_FUNCEXIT((""));

	*out_len = len;
	*out_hdl = hdl;

	return SLIM_E_OK;

failure:
	if (hdl != slim_nil)
		slim_vhandle_free(hdl);
	SLIM_LOG_FUNCENTER(L2CacheFile, Close, fd, (""));
	(*iself->fFileCloseProc)(fd);
	SLIM_LOG_FUNCEXIT((""));

	return err;
}

static slim_bool
THTTPL2Cache_SyncCacheInfo(THTTPL2Cache *iself)
{
	slim_int err;
	slim_int total_len;
	slim_byte *buf;
	slim_vhandle h;

	if (iself == slim_nil)
		return slim_false;

	if (!iself->fStart)
		return slim_false;

	/* flush FAT to disk */
	if (!iself->fNeedSyncCacheInfo)
		return slim_false;

	iself->fNeedSyncCacheInfo = slim_false;

	/* get total fat len to reduce unnecessary realloc */
	total_len = SLIM_L2CACHE_HEADER_SIZE + iself->fTotalEntrySize;

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
	h = slim_vhandle_alloc(total_len);
	SLIM_FROM_POP();
	if (h == slim_nil)
		return slim_false;

	buf = slim_vhandle_lock(h);
	THTTPL2Cache_SerializeFAT(iself, buf + SLIM_L2CACHE_HEADER_SIZE, iself->fTotalEntrySize);
	THTTPL2Cache_WriteDigest(iself, buf + SLIM_L2CACHE_HEADER_SIZE, iself->fTotalEntrySize, buf);
	err = THTTPL2Cache_WriteFATFile(iself, buf, iself->fTotalEntrySize + SLIM_L2CACHE_HEADER_SIZE);
	slim_vhandle_unlock(h);

	slim_vhandle_free(h);

	return (err == SLIM_E_OK ? slim_true : slim_false);
}

static slim_bool
THTTPL2Cache_Start(THTTPL2Cache *iself)
{
	slim_int err;
	slim_int len;
	slim_int version;
	slim_byte *buf;
	slim_vhandle hdl;

	SLIM_ASSERT(iself != slim_nil);

	THTTP_CACHE_DP(&iself->fBase, ("[L2] Start"));

	if (iself->fStart)
		return slim_true;	/* already started */

	iself->fStart = slim_true;

	iself->fTotalEntrySize = 0;
	iself->fTotalContentSize = iself->fTotalFileSize = 0;
	iself->fTotalStickedContentSize = iself->fTotalStickedFileSize = 0;

	if (iself->fDirName == slim_nil || iself->fFatName == slim_nil || iself->fExtName == slim_nil)
		return slim_true;

	/* file name is  [ DIRNAME + DELIMITER ] + xxxxxxxx + EXTNAME */
	iself->fFileNameLength = (TString_Length(iself->fDirName) > 0 ? TString_Length(iself->fDirName) + 1 : 0) +
		8 + TString_Length(iself->fExtName);

	hdl = slim_nil;
	len = 0;

	/* read cache FAT */
	err = THTTPL2Cache_ReadFATFile(iself, &hdl, &len);
	if (err != SLIM_E_OK)
		goto failure;

	buf = (slim_byte *)slim_vhandle_lock(hdl);

	/* verify */
	err = THTTPL2Cache_VerifyDigest(iself, buf, len, &version);
	if (err != SLIM_E_OK) {
		slim_vhandle_unlock(hdl);
		goto failure;
	}

	SLIM_ASSERT(version == 2);
	SLIM_SS_FORWARD(buf, len, SLIM_L2CACHE_HEADER_SIZE);

	/* build LRU list from FAT */
	err = THTTPL2Cache_DeserializeFAT(iself, buf, len);
	slim_vhandle_unlock(hdl);

	if (err != SLIM_E_OK)
		goto failure;

	slim_vhandle_free(hdl);
	return slim_true;

failure:
	SLIM_ASSERT(iself->fFileDeleteAllProc != slim_nil);
	if (hdl != slim_nil)
		slim_vhandle_free(hdl);
	if (err == SLIM_E_GENERIC) {
		SLIM_LOG_FUNCENTER(L2CacheFile, DeleteAll, iself, (""));
		(*iself->fFileDeleteAllProc)(iself);
		SLIM_LOG_FUNCEXIT((""));
	}

	return (err == SLIM_E_NOMEM ? slim_false : slim_true);
}

static void
THTTPL2Cache_DeleteX(THTTPL2Cache *iself, slim_pix in_pix, slim_int in_delete_file)
{
	TSpecList *list;
	THTTPL2CacheEntry *entry;

	SLIM_ASSERT(iself != slim_nil);

	if (!iself->fStart)
		return;

	list = &iself->fBase.fList;

	slim_htcache_hash_remove(&iself->fBase.fHash, in_pix);

	entry = TSpecList_LocateItem(list, in_pix);
	iself->fTotalEntrySize -= THTTPL2CacheEntry_EntrySize(entry);
	iself->fTotalContentSize -= THTTPL2CacheEntry_ContentSize(entry);
	iself->fTotalFileSize -= THTTPL2CacheEntry_FileSize(entry, iself->fRoundUpUnit);
	SLIM_ASSERT(iself->fTotalEntrySize >= 0);
	SLIM_ASSERT(iself->fTotalContentSize >= 0);
	SLIM_ASSERT(iself->fTotalFileSize >= 0);
	SLIM_ASSERT(THTTPL2CacheEntry_Sticky(entry) == 0);
	if (THTTPL2CacheEntry_Sticky(entry) > 0) {
		iself->fTotalStickedContentSize -= THTTPL2CacheEntry_ContentSize(entry);
		iself->fTotalStickedFileSize -= THTTPL2CacheEntry_FileSize(entry, iself->fRoundUpUnit);
		SLIM_ASSERT(iself->fTotalStickedContentSize >= 0);
		SLIM_ASSERT(iself->fTotalStickedFileSize >= 0);
	}
	THTTPL2CacheEntry_Tidy(entry, iself, in_delete_file);
	TSpecList_UnlocateItem(list, in_pix);

	TSpecList_Remove(list, in_pix);
	iself->fNeedSyncCacheInfo = slim_true;

	THTTP_CACHE_NTFY(&iself->fBase, CACHE_NTFY_DEL, in_pix);
}

static slim_pix
THTTPL2Cache_Find(THTTPL2Cache *iself, THTTPCacheKey *in_key)
{
	slim_pix pix;

	SLIM_ASSERT(iself != slim_nil);

	THTTP_CACHE_DP(&iself->fBase, ("[%s] Find", iself->fBase.fName));
	THTTP_CACHE_DP_URL(&iself->fBase, in_key->fURL);

	pix = slim_htcache_hash_find(&iself->fBase.fHash, in_key);
	if (pix == slim_pix_nil) {
		THTTP_CACHE_DP(&iself->fBase, ("[%s] \tNot Found", iself->fBase.fName));
		return slim_pix_nil;
	}
	return pix;
}

static void
THTTPL2Cache_Delete(THTTPL2Cache *iself, slim_pix in_pix)
{
	SLIM_ASSERT(iself != slim_nil);

	if (!iself->fStart)
		return;

#ifdef SLIM_CONFIG_HTTP_CACHE_DEBUG
	{
		THTTPL2CacheEntry *entry;

		entry = TSpecList_LockItem(&iself->fBase.fList, in_pix);
		THTTP_CACHE_DP(&iself->fBase, ("[L2] Delete"));
		THTTP_CACHE_DP_URL(&iself->fBase, entry->fBase.fBase.fKey.fURL);
		TSpecList_UnlockItem(&iself->fBase.fList, in_pix);
	}
#endif

	THTTPL2Cache_DeleteX(iself, in_pix, SLIM_L2CENTRY_TIDY_DELETE_FILE);
}

static slim_bool
THTTPL2Cache_ClearX(THTTPL2Cache *iself, slim_int in_delete_file, slim_bool in_all)
{
	slim_pix pix, next;
	slim_bool result, remove;
	TSpecList *list;
	THTTPL2CacheEntry *entry;

	SLIM_ASSERT(iself != slim_nil);

	result = slim_false;

	list = &iself->fBase.fList;
	pix = TSpecList_First(list);
	while (pix) {
		next = TSpecList_Next(list, pix);
		entry = TSpecList_LocateItem(list, pix);
		remove = (in_all || THTTPL2CacheEntry_Sticky(entry) == 0);
		TSpecList_UnlocateItem(list, pix);
		if (remove) {
			THTTPL2Cache_DeleteX(iself, pix, in_delete_file);
			result = slim_true;
		}
		pix = next;
	}
	return result;
}

static slim_bool
THTTPL2Cache_Clear(THTTPL2Cache *iself, slim_bool in_all)
{
	slim_bool result;

	SLIM_ASSERT(iself != slim_nil);

	THTTP_CACHE_DP(&iself->fBase, ("[L2] Clear"));

	if (!iself->fStart)
		return slim_false;

	result = THTTPL2Cache_ClearX(iself, SLIM_L2CENTRY_TIDY_DELETE_FILE, in_all);

	/* sync l2 cache info (there is no cached data) */
	THTTPL2Cache_SyncCacheInfo(iself);

	if (in_all) {
		/*
			delete all files related L2 cache.
			"garbage" files which are not recoreded in the entry list are deleted.
			CAUTION!!! FAT file is also deleted.
		*/
		SLIM_ASSERT(iself->fFileDeleteAllProc != slim_nil);
		SLIM_LOG_FUNCENTER(L2CacheFile, DeleteAll, iself, (""));
		(*iself->fFileDeleteAllProc)(iself);
		SLIM_LOG_FUNCEXIT((""));
	}

	return result;
}

static slim_bool THTTPL2Cache_PurgeByExpires(THTTPL2Cache *iself);

static void
THTTPL2Cache_End(THTTPL2Cache *iself)
{
	SLIM_ASSERT(iself != slim_nil);

	THTTP_CACHE_DP(&iself->fBase, ("[L2] End"));

	if (!iself->fStart)
		return;

	THTTPL2Cache_PurgeByExpires(iself);

	/* sync l2 cache info */
	THTTPL2Cache_SyncCacheInfo(iself);

	/* DO NOT CALL L2Clear! L2Clear cleans up all of disk cache */
	THTTPL2Cache_ClearX(iself, SLIM_L2CENTRY_TIDY_DELETE_HISTORY_ONLY_FILE, slim_true /* delte all */);

	iself->fStart = slim_false;
}

slim_int
THTTPL2Cache_GetTotalSize(THTTPL2Cache *iself, slim_bool in_only_content, slim_bool in_only_sticky)
{
	slim_int fat_size;

	SLIM_ASSERT(iself != slim_nil);

	if (!iself->fStart)
		return 0;

	if (in_only_content) {
		if (in_only_sticky)
			return iself->fTotalStickedContentSize;
		else
			return iself->fTotalContentSize;
	} else {
		fat_size = SLIM_ROUNDUP(iself->fTotalEntrySize + SLIM_L2CACHE_HEADER_SIZE, iself->fRoundUpUnit);
		if (in_only_sticky)
			return iself->fTotalStickedFileSize + fat_size;
		else
			return iself->fTotalFileSize + fat_size;
	}
}

static slim_int
THTTPL2Cache_GetEntrySizeByCoreSpec(THTTPL2Cache *iself, THTTPCacheKey *in_key, TContentCoreSpec in_core_spec, 
									slim_int *out_entry_size, slim_int *out_info_size, slim_int *out_content_size)
{
	slim_int d;
	slim_int entry_size, info_size, content_size;

	SLIM_ASSERT(iself != slim_nil);
	SLIM_ASSERT(in_core_spec != slim_nil);

	if (iself->fStart) {
		/* calculate entry size */
		entry_size = SLIM_ROUNDUP(
						4 * 20 + 
						THTTPCacheKey_URLLen(in_key) + 
						THTTPCacheKey_PostDataLen(in_key) + 
						TContentCoreSpec_ValidatorETagLength(in_core_spec) + 
						TContentCoreSpec_ValidatorDateLength(in_core_spec) + 
						iself->fFileNameLength, SLIM_CONFIG_CC_STRUCTALIGN);
		info_size = TContentCoreSpec_HeaderLength(in_core_spec) + TContentCoreSpec_CertListSize(in_core_spec);
		content_size = TContentCoreSpec_CurrentLength(in_core_spec);
	} else {
		entry_size = info_size = content_size = 0;
	}

	if (out_entry_size)
		*out_entry_size = entry_size;
	if (out_info_size)
		*out_info_size = info_size;
	if (out_content_size)
		*out_content_size = content_size;

	if (iself->fTotalEntrySize > 0) {
		d = SLIM_ROUNDUP(iself->fTotalEntrySize + SLIM_L2CACHE_HEADER_SIZE + entry_size, iself->fRoundUpUnit)
			- SLIM_ROUNDUP(iself->fTotalEntrySize + SLIM_L2CACHE_HEADER_SIZE, iself->fRoundUpUnit);
	} else {
		d = SLIM_ROUNDUP(iself->fTotalEntrySize + SLIM_L2CACHE_HEADER_SIZE + entry_size, iself->fRoundUpUnit);
	}

	return d + SLIM_ROUNDUP(info_size + content_size, iself->fRoundUpUnit);
}

static slim_int
THTTPL2Cache_ReadInfo(THTTPL2Cache *iself, THTTPCacheInfo *in_info, TContentCoreSpec out_core_spec)
{
	TString etag = slim_nil;
	TString date = slim_nil;

	if (in_info->fBase.fValidatorETag != slim_nil) {
		SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
		etag = String_NewTS(in_info->fBase.fValidatorETag);
		SLIM_FROM_POP();
		if (etag == slim_nil)
			goto failure;
	}

	if (in_info->fBase.fValidatorDate != slim_nil) {
		SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
		date = String_NewTS(in_info->fBase.fValidatorDate);
		SLIM_FROM_POP();
		if (date == slim_nil)
			goto failure;
	}

	TContentCoreSpec_SetFlag(out_core_spec, in_info->fBase.fFlag, slim_true);
	TContentCoreSpec_SetCurrentLength(out_core_spec, in_info->fBase.fContentLength);
	TContentCoreSpec_SetContentLength(out_core_spec, in_info->fBase.fContentLength);
	TContentCoreSpec_SetOriginLength(out_core_spec, in_info->fBase.fOriginLength);
	TContentCoreSpec_SetTime(out_core_spec, &in_info->fBase.fTime);
	TContentCoreSpec_SetContentType(out_core_spec, in_info->fContentType);
	TContentCoreSpec_SetExpiresX(out_core_spec, in_info->fBase.fExpireType, &in_info->fBase.fExpires);
	TContentCoreSpec_SetValidatorETag(out_core_spec, etag);
	TContentCoreSpec_SetValidatorDate(out_core_spec, date);

	return SLIM_E_OK;

failure:
	if (etag != slim_nil)
		TString_Delete(etag);

	return SLIM_E_NOMEM;
}

/* 
	create objects, 
	read data from file 
	and put objects into TContentCoreSpec
*/
static slim_int
THTTPL2Cache_ReadFile(THTTPL2Cache *iself, TString in_name, THTTPCacheInfo *in_info, TContentCoreSpec out_core_spec)
{
	slim_int fd;
	slim_int err;
	slim_int len, nread;
	slim_byte *buf;
	slim_char *name;

	TString header = slim_nil;
	slim_vhandle content = slim_nil;
	TCertList cert_list = slim_nil;
	slim_handle flat_cert_list = slim_nil;

	SLIM_ASSERT(in_name != slim_nil);
	SLIM_ASSERT(out_core_spec != slim_nil);

	name = TString_Lock(in_name);
	SLIM_LOG_FUNCENTER(L2CacheFile, Open, 0, ("readopen %s", name));
	fd = (iself->fFileOpenProc)(name, SLIM_STREAM_READ);
	SLIM_LOG_FUNCEXIT(("ret=%d", fd));
	TString_Unlock(in_name);
	if (fd == -1)
		return SLIM_E_NOTFOUND;

	err = SLIM_E_NOMEM;

	if (in_info->fHeaderLength > 0) {
		SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
		header = String_NewSS(slim_nil, in_info->fHeaderLength);
		SLIM_FROM_POP();
		if (header == slim_nil)
			goto failure;
		buf = (slim_byte *)TString_Lock(header);
		for (len = in_info->fHeaderLength; len > 0; buf += nread, len -= nread) {
			SLIM_LOG_FUNCENTER(L2CacheFile, Read, fd, ("size=%d", len));
			nread = (*iself->fFileReadProc)(fd, buf, len);
			SLIM_LOG_FUNCEXIT(("ret=%d", nread));
			if (nread <= 0)
				break;
		}
		TString_Unlock(header);
		if (len > 0) {
			err = SLIM_E_GENERIC;
			goto failure;
		}
	}

	if (in_info->fBase.fContentLength > 0) {
		SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
		content = slim_vhandle_alloc(in_info->fBase.fContentLength);
		SLIM_FROM_POP();
		if (content == slim_nil)
			goto failure;
		buf = (slim_byte *)slim_vhandle_lock(content);
		for (len = in_info->fBase.fContentLength; len > 0; buf += nread, len -= nread) {
			SLIM_LOG_FUNCENTER(L2CacheFile, Read, fd, ("size=%d", len));
			nread = (*iself->fFileReadProc)(fd, buf, len);
			SLIM_LOG_FUNCEXIT(("ret=%d", nread));
			if (nread <= 0)
				break;
		}
		slim_vhandle_unlock(content);
		if (len > 0) {
			err = SLIM_E_GENERIC;
			goto failure;
		}
	}

	if (in_info->fCertListSize > 0) {
		SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
		cert_list = CertList_New(SLIM_CERTLIST_TYPE_SERVER);
		SLIM_FROM_POP();
		if (cert_list == slim_nil)
			goto failure;
		SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
		flat_cert_list = slim_handle_alloc(in_info->fCertListSize);
		SLIM_FROM_POP();
		if (flat_cert_list == slim_nil)
			goto failure;
		buf = (slim_byte *)slim_handle_lock(flat_cert_list);
		for (len = in_info->fCertListSize; len > 0; buf += nread, len -= nread) {
			SLIM_LOG_FUNCENTER(L2CacheFile, Read, fd, ("size=%d", len));
			nread = (*iself->fFileReadProc)(fd, buf, len);
			SLIM_LOG_FUNCEXIT(("ret=%d", nread));
			if (nread <= 0)
				break;
		}
		slim_handle_unlock(flat_cert_list);
		if (len > 0) {
			err = SLIM_E_GENERIC;
			goto failure;
		}
		SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
		if (!TCertList_Deserialize(cert_list, flat_cert_list)) {
			SLIM_FROM_POP();
			goto failure;	/* Ugh!: no memory or file destruction */
		}
		SLIM_FROM_POP();
		slim_handle_free(flat_cert_list);
	}

	SLIM_LOG_FUNCENTER(L2CacheFile, Close, fd, (""));
	(*iself->fFileCloseProc)(fd);
	SLIM_LOG_FUNCEXIT((""));

	TContentCoreSpec_SetHeader(out_core_spec, header);
	TContentCoreSpec_SetContent(out_core_spec, content);
	TContentCoreSpec_SetCertList(out_core_spec, cert_list);

	return SLIM_E_OK;

failure:
	SLIM_LOG_FUNCENTER(L2CacheFile, Close, fd, (""));
	(*iself->fFileCloseProc)(fd);
	SLIM_LOG_FUNCEXIT((""));
	if (header != slim_nil)
		TString_Delete(header);
	if (content != slim_nil)
		slim_vhandle_free(content);
	if (cert_list != slim_nil)
		TCertList_Delete(cert_list);
	if (flat_cert_list != slim_nil)
		slim_handle_free(flat_cert_list);

	return err;
}

static slim_int
THTTPL2Cache_Read(THTTPL2Cache *iself, slim_pix in_pix, TContentCoreSpec *out_core_spec)
{
	slim_int err;
	TString file_name;
	THTTPCacheInfo info;
	THTTPL2CacheEntry *entry;
	TContentCoreSpec core_spec;

	SLIM_ASSERT(iself != slim_nil);
	SLIM_ASSERT(in_pix != slim_pix_nil);
	SLIM_ASSERT(out_core_spec != slim_nil);

	if (!iself->fStart)
		return SLIM_E_GENERIC;

	core_spec = ContentCoreSpec_New();
	if (core_spec == slim_nil)
		return SLIM_E_NOMEM;

#ifdef SLIM_CONFIG_HTTP_CACHE_DEBUG
	entry = TSpecList_LockItem(&iself->fBase.fList, in_pix);
	THTTP_CACHE_DP(&iself->fBase, ("[L2] Read"));
	THTTP_CACHE_DP_URL(&iself->fBase, entry->fBase.fBase.fKey.fURL);
	TSpecList_UnlockItem(&iself->fBase.fList, in_pix);
#endif

	entry = TSpecList_LocateItem(&iself->fBase.fList, in_pix);
	file_name = entry->fFileName;
	info = entry->fInfo;
	TSpecList_UnlocateItem(&iself->fBase.fList, in_pix);

	err = THTTPL2Cache_ReadInfo(iself, &info, core_spec);
	if (err != SLIM_E_OK)
		goto failure;

	err = THTTPL2Cache_ReadFile(iself, file_name, &info, core_spec);
	if (err != SLIM_E_OK)
		goto failure;

	/*
		DO NOT DELETE ENTRY. 
		L1 entry should be moved (move to memory and delete from L1),
		L2 entry should be copied (copy to memory and still exist in L2)
	*/
	*out_core_spec = core_spec;
	return SLIM_E_OK;

failure:
	TContentCoreSpec_Delete(core_spec);

	return err;
}

#define SLIM_L2CACHE_NUMBER_LIMIT	100000000

static TString
THTTPL2Cache_MakeFileName(THTTPL2Cache *iself, slim_int *out_no)
{
	slim_int no, new_no, max_no;
	slim_int len;
	slim_bool format_result;
	slim_char buf[11];
	TString file_name;
	TStringFormatCookie cookie;
	TSpecList *list;
	TListVisit visit;
	THTTPL2CacheEntry *entry;

	new_no = 1;
	max_no = -1;

	list = &iself->fBase.fList;

	/* find new cache entry no, make cache file name */
	if (TSpecList_BeginVisit(list, slim_pix_nil, &visit)) {
		entry = TSpecList_VisitFirst(list, &visit);
		while (entry != slim_nil) {
			/* make new no as small as possible, by 1 pass */
			no = entry->fCacheEntryNo;
			if (no > max_no)
				max_no = no;
			if (no == new_no)
				new_no = max_no + 1;
			entry = TSpecList_VisitNext(list, &visit);
		}
		TSpecList_EndVisit(list, &visit);
	}
	SLIM_ASSERT(new_no < SLIM_L2CACHE_NUMBER_LIMIT);
	
	*out_no = new_no;
	len = slim_format_int(buf, new_no);
	if (iself->fDirNameLen > 0) {
		/* append dir + delimiter */
		SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
		file_name = String_NewSS(TString_Lock(iself->fDirName), iself->fDirNameLen);
		TString_Unlock(iself->fDirName);
		SLIM_FROM_POP();
		if (file_name == slim_nil)
			goto failure;
		TString_ContinueFormat(file_name, &cookie, iself->fDirNameLen);
		format_result = TString_FormatSS(file_name, &cookie, &iself->fDelimiter, 1);
	} else {
		SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
		file_name = String_NewSS(slim_nil, 8); /* 8 is hint */
		SLIM_FROM_POP();
		if (file_name == slim_nil)
			goto failure;
		TString_ContinueFormat(file_name, &cookie, 0);
		format_result = slim_true;
	}
	format_result = format_result && TString_FormatSS(file_name, &cookie, SLIM_T("00000000"), 8 - len);
	format_result = format_result && TString_FormatSS(file_name, &cookie, buf, len);
	format_result = format_result && TString_FormatTS(file_name, &cookie, iself->fExtName);
	TString_EndFormat(file_name, &cookie);
	if (!format_result)
		goto failure;
	SLIM_ASSERT(TString_Length(file_name) == iself->fFileNameLength);

	return file_name;

failure:
	if (file_name != slim_nil)
		TString_Delete(file_name);

	return slim_nil;
}

static slim_int
THTTPL2Cache_WriteInfo(THTTPL2Cache *iself, TContentCoreSpec in_core_spec, THTTPCacheInfo *out_info)
{
	TString etag, date;

	SLIM_ASSERT(in_core_spec != slim_nil);
	SLIM_ASSERT(out_info != slim_nil);

	out_info->fBase.fFlag = TContentCoreSpec_Flag(in_core_spec);
	if (iself->fBase.fStoreHeader)
		out_info->fHeaderLength = TContentCoreSpec_HeaderLength(in_core_spec);
	else
		out_info->fHeaderLength = 0;
	out_info->fBase.fContentLength = TContentCoreSpec_CurrentLength(in_core_spec);
	out_info->fBase.fOriginLength = TContentCoreSpec_OriginLength(in_core_spec);
	out_info->fCertListSize = TContentCoreSpec_CertListSize(in_core_spec);
	out_info->fContentType = TContentCoreSpec_ContentType(in_core_spec);
	etag = TContentCoreSpec_ValidatorETag(in_core_spec);
	date = TContentCoreSpec_ValidatorDate(in_core_spec);
	TContentCoreSpec_Time(in_core_spec, &out_info->fBase.fTime);
	TContentCoreSpec_Expires(in_core_spec, &out_info->fBase.fExpireType, &out_info->fBase.fExpires);

	if (etag != slim_nil) {
		out_info->fBase.fValidatorETag = String_NewTS(etag);
		if (out_info->fBase.fValidatorETag == slim_nil)
			goto failure;
	}

	if (date != slim_nil) {
		out_info->fBase.fValidatorDate = String_NewTS(date);
		if (out_info->fBase.fValidatorDate == slim_nil)
			goto failure;
	}

	return SLIM_E_OK;

failure:
	THTTPCacheInfo_Tidy(out_info, slim_false);

	return SLIM_E_NOMEM;
}

static slim_int
THTTPL2Cache_WriteFile(THTTPL2Cache *iself, TString in_file_name, 
					   THTTPCacheInfo *in_info, TContentCoreSpec in_core_spec)
{
	slim_int fd;
	slim_int err;
	slim_int len, nwritten;
	slim_char *file_name;
	slim_byte *buf;
	TString header;
	slim_vhandle content;
	TCertList cert_list;
	slim_handle flat_cert_list;

	file_name = TString_Lock(in_file_name);
	SLIM_LOG_FUNCENTER(L2CacheFile, Open, 0, ("writeopen %s", file_name));
	fd = (iself->fFileOpenProc)(file_name, SLIM_STREAM_CREATE | SLIM_STREAM_WRITE);
	SLIM_LOG_FUNCEXIT(("ret=%d", fd));
	TString_Unlock(in_file_name);
	if (fd == -1)
		return SLIM_E_GENERIC;

	err = SLIM_E_GENERIC;

	if (in_info->fHeaderLength > 0) {
		header = TContentCoreSpec_Header(in_core_spec);
		SLIM_ASSERT(header != slim_nil);
		buf = (slim_byte *)TString_Lock(header);
		for (len = in_info->fHeaderLength; len > 0; buf += nwritten, len -= nwritten) {
			SLIM_LOG_FUNCENTER(L2CacheFile, Write, fd, ("size=%d", len));
			nwritten = (*iself->fFileWriteProc)(fd, buf, len);
			SLIM_LOG_FUNCEXIT(("ret=%d", nwritten));
			if (nwritten <= 0)
				break;
		}
		TString_Unlock(header);
		if (len > 0)
			goto failure;
	}

	if (in_info->fBase.fContentLength > 0) {
		content = TContentCoreSpec_Content(in_core_spec);
		SLIM_ASSERT(content != slim_nil);
		buf = (slim_byte *)slim_vhandle_lock(content);
		for (len = in_info->fBase.fContentLength; len > 0; buf += nwritten, len -= nwritten) {
			SLIM_LOG_FUNCENTER(L2CacheFile, Write, fd, ("size=%d", len));
			nwritten = (*iself->fFileWriteProc)(fd, buf, len);
			SLIM_LOG_FUNCEXIT(("ret=%d", nwritten));
			if (nwritten <= 0)
				break;
		}
		slim_vhandle_unlock(content);
		if (len > 0)
			goto failure;
	}

	if (in_info->fCertListSize > 0) {
		cert_list = TContentCoreSpec_CertList(in_core_spec);
		SLIM_ASSERT(cert_list != slim_nil);
		flat_cert_list = TCertList_Serialize(cert_list);
		if (flat_cert_list == slim_nil) {
			err = SLIM_E_NOMEM;
			goto failure;
		}
		buf = (slim_byte *)slim_handle_lock(flat_cert_list);
		for (len = in_info->fCertListSize; len > 0; buf += nwritten, len -= nwritten) {
			SLIM_LOG_FUNCENTER(L2CacheFile, Write, fd, ("size=%d", len));
			nwritten = (*iself->fFileWriteProc)(fd, buf, len);
			SLIM_LOG_FUNCEXIT(("ret=%d", nwritten));
			if (nwritten <= 0)
				break;
		}
		slim_handle_unlock(flat_cert_list);
		slim_handle_free(flat_cert_list);
		if (len > 0)
			goto failure;
	}

	SLIM_LOG_FUNCENTER(L2CacheFile, Close, fd, (""));
	(*iself->fFileCloseProc)(fd);
	SLIM_LOG_FUNCEXIT((""));

	return SLIM_E_OK;

failure:
	SLIM_LOG_FUNCENTER(L2CacheFile, Close, fd, (""));
	(*iself->fFileCloseProc)(fd);
	SLIM_LOG_FUNCEXIT((""));
	file_name = TString_Lock(in_file_name);
	SLIM_LOG_FUNCENTER(L2CacheFile, Delete, 0, ("%s", file_name));
	(*iself->fFileDeleteProc)(file_name);
	SLIM_LOG_FUNCEXIT((""));
	TString_Unlock(in_file_name);

	return err;
}

static slim_bool
THTTPL2Cache_WriteX(THTTPL2Cache *iself, THTTPCacheKey *in_key, TContentCoreSpec in_core_spec)
{
	slim_int err;
	slim_pix pix;
	TSpecList *list;
	THTTPL2CacheEntry entry;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&entry, 0, sizeof(THTTPL2CacheEntry));
#endif

	SLIM_ASSERT(iself != slim_nil);

	if (!iself->fStart)
		return slim_false;

	if (TContentCoreSpec_IsMemoryOnly(in_core_spec))
		return slim_true;

	if (TContentCoreSpec_IsForwardLock(in_core_spec))
		return slim_false;

	THTTP_CACHE_DP(&iself->fBase, ("[%s] \tL2Write", iself->fBase.fName));

	list = &iself->fBase.fList;

	THTTPL2CacheEntry_Tidy(&entry, iself, SLIM_L2CENTRY_TIDY_NEW);

	THTTPL2Cache_GetEntrySizeByCoreSpec(
		iself, in_key, in_core_spec, 
		&entry.fBase.fEntrySize, &entry.fBase.fInfoSize, &entry.fBase.fContentSize);

	if (!THTTPCacheKey_DeepCopy(&entry.fBase.fBase.fKey, in_key))
		goto failure;

	entry.fFileName = THTTPL2Cache_MakeFileName(iself, &entry.fCacheEntryNo);
	if (entry.fFileName == slim_nil)
		goto failure;

	err = THTTPL2Cache_WriteInfo(iself, in_core_spec, &entry.fInfo);
	if (err != SLIM_E_OK)
		goto failure;

	err = THTTPL2Cache_WriteFile(iself, entry.fFileName, &entry.fInfo, in_core_spec);
	if (err != SLIM_E_OK)
		goto failure;

	/* allocate new entry as most recently used (insert at head of LRU list) */
	pix = TSpecList_Prepend(list, &entry);
	if (pix == slim_pix_nil)
		goto failure;

	slim_htcache_hash_insert(&iself->fBase.fHash, pix, &entry.fBase.fBase, slim_true);
	TSpecList_SetItem(list, pix, &entry);
	iself->fNeedSyncCacheInfo = slim_true;

	iself->fTotalEntrySize += THTTPL2CacheEntry_EntrySize(&entry);
	iself->fTotalContentSize += THTTPL2CacheEntry_ContentSize(&entry);
	iself->fTotalFileSize += THTTPL2CacheEntry_FileSize(&entry, iself->fRoundUpUnit);
	SLIM_ASSERT(iself->fTotalEntrySize >= 0);
	SLIM_ASSERT(iself->fTotalContentSize >= 0);
	SLIM_ASSERT(iself->fTotalFileSize >= 0);

	THTTP_CACHE_NTFY(&iself->fBase, CACHE_NTFY_ADD, pix);

	/* DO NOT sync here. L2SyncCacheInfo will be called by ContentProgress */
	return slim_true;

failure:
	THTTPL2CacheEntry_Tidy(&entry, iself, SLIM_L2CENTRY_TIDY_DELETE_FILE);

	return slim_false;
}

static slim_int
THTTPL2Cache_Stick(THTTPL2Cache *iself, slim_pix in_pix, slim_int in_stick, slim_bool *out_isdelete)
{
	slim_int sticky;
	slim_bool memory_only;
	TSpecList *list;
	THTTPL2CacheEntry *entry;

	SLIM_ASSERT(iself != slim_nil);
	SLIM_ASSERT(in_pix != slim_pix_nil);
	SLIM_ASSERT(SLIM_ABS(in_stick) == 1);

	list = &iself->fBase.fList;

	entry = TSpecList_LocateItem(list, in_pix);
	sticky = THTTPL2CacheEntry_Stick(entry, in_stick);
	memory_only = THTTPCacheInfo_IsMemoryOnly(&entry->fInfo);
	if (THTTPCacheInfo_IsForwardLock(&entry->fInfo))
		memory_only = slim_true;
	SLIM_ASSERT(sticky == 0 || sticky == 1);
	if (in_stick == 1 && sticky == 1) {
		iself->fTotalStickedContentSize += THTTPL2CacheEntry_ContentSize(entry);
		iself->fTotalStickedFileSize += THTTPL2CacheEntry_FileSize(entry, iself->fRoundUpUnit);
		SLIM_ASSERT(iself->fTotalStickedContentSize >= 0);
		SLIM_ASSERT(iself->fTotalStickedFileSize >= 0);
	} else if (in_stick == -1 && sticky == 0) {
		iself->fTotalStickedContentSize -= THTTPL2CacheEntry_ContentSize(entry);
		iself->fTotalStickedFileSize -= THTTPL2CacheEntry_FileSize(entry, iself->fRoundUpUnit);
		SLIM_ASSERT(iself->fTotalStickedContentSize >= 0);
		SLIM_ASSERT(iself->fTotalStickedFileSize >= 0);
	}
	TSpecList_UnlocateItem(list, in_pix);

	*out_isdelete = slim_false;
	if (sticky == 0 && memory_only) {
		THTTPL2Cache_Delete(iself, in_pix);
		*out_isdelete = slim_true;
	}

	return sticky;
}

static slim_pix
THTTPL2Cache_GetUnstickyLRU(THTTPL2Cache *iself)
{
	slim_pix pix;
	TSpecList *list;
	TListVisit visit;
	THTTPL2CacheEntry *entry;

	list = &iself->fBase.fList;

	if (TSpecList_BeginVisit(list, slim_pix_nil, &visit)) {
		entry = TSpecList_VisitLast(list, &visit);
		while (entry != slim_nil) {
			if (THTTPL2CacheEntry_Sticky(entry) <= 0 && 
				!THTTPL2CacheEntry_IsDoNotPurge(entry)) {
				THTTP_CACHE_DP(&iself->fBase, ("[%s] \tGetUnstickyLRU", iself->fBase.fName));
				THTTP_CACHE_DP_URL(&iself->fBase, THTTPL2CacheEntry_URL(entry));
				pix = TListVisit_CurrentPix(&visit);
				TSpecList_EndVisit(list, &visit);
				return pix;
			}
			entry = TSpecList_VisitPrev(list, &visit);
		}
		TSpecList_EndVisit(list, &visit);
	}

	THTTP_CACHE_DP(&iself->fBase, ("[%s] \tNotFound", iself->fBase.fName));
	return slim_pix_nil;
}

static slim_bool
THTTPL2Cache_PurgeByEntries(THTTPL2Cache *iself)
{
	slim_pix pix;
	TSpecList *list;

	SLIM_ASSERT(iself != slim_nil);

	if (iself == slim_nil)
		return slim_false;

	THTTP_CACHE_DP(&iself->fBase, ("[%s] PurgeByEntries", iself->fBase.fName));

	if (iself->fBase.fLimitEntries < 0)
		return slim_true;	/* negative value means unlimited */

	list = &iself->fBase.fList;

	while (TSpecList_Length(list) > iself->fBase.fLimitEntries) {
		pix = THTTPL2Cache_GetUnstickyLRU(iself);
		if (pix == slim_pix_nil)
			return slim_false;
		THTTPL2Cache_Delete(iself, pix);
	}

	return slim_true;
}

static slim_bool
THTTPL2Cache_PurgeByExpires(THTTPL2Cache *iself)
{
	slim_pix pix, next;
	TSpecList *list;
	slim_time time;
	slim_bool purge, time_avail;
	THTTPL2CacheEntry *entry;
	THTTPCacheInfo *info;

	SLIM_ASSERT(iself != slim_nil);
	if (iself == slim_nil)
		return slim_false;

	THTTP_CACHE_DP(&iself->fBase, ("[%s] PurgeByExpires", iself->fBase.fName));

	list = &iself->fBase.fList;

	pix = TSpecList_First(list);
	if (pix == slim_pix_nil)
		return slim_true;

	time_avail = slim_time_currenttime(&time);

	do {
		next = TSpecList_Next(list, pix);
		entry = TSpecList_LocateItem(list, pix);
		info = &entry->fInfo;
		if (THTTPL2CacheEntry_IsDoNotPurge(entry)) {
			purge = slim_false;
		} else if (THTTPL2CacheEntry_Sticky(entry) > 0) {
			purge = slim_false;
		} else if (info->fBase.fExpireType != SLIM_CONTENT_EXPIRE_VALID) {
			purge = slim_false;
		} else if (!time_avail || slim_time_cmp_less_than(&info->fBase.fExpires, &time)) {
			purge = slim_true;
		} else {
			purge = slim_false;
		}
		if (purge) {
			THTTPCacheInfo_SetExpired(info, slim_true);
			iself->fNeedSyncCacheInfo = slim_true;
		}
		TSpecList_UnlocateItem(list, pix);
		pix = next;
	} while (pix != slim_pix_nil);

	return slim_true;
}

static slim_bool
THTTPL2Cache_PurgeBySize(THTTPL2Cache *iself, slim_int in_total_size, slim_int in_total_content_size)
{
	slim_pix pix;

	SLIM_ASSERT(iself != slim_nil);

	if (iself == slim_nil)
		return slim_false;

	in_total_size -= SLIM_ROUNDUP(iself->fTotalEntrySize + SLIM_L2CACHE_HEADER_SIZE, iself->fRoundUpUnit);
	if (in_total_size < 0)
		in_total_size = 0;

	while (iself->fTotalFileSize > in_total_size) {
		pix = THTTPL2Cache_GetUnstickyLRU(iself);
		if (pix == slim_pix_nil)
			return slim_false;
		THTTPL2Cache_Delete(iself, pix);
	}

	while (iself->fTotalContentSize > in_total_content_size) {
		pix = THTTPL2Cache_GetUnstickyLRU(iself);
		if (pix == slim_pix_nil)
			return slim_false;
		THTTPL2Cache_Delete(iself, pix);
	}

	return slim_true;
}

static slim_bool
THTTPL2Cache_Write(THTTPL2Cache *iself, THTTPCacheKey *in_key, TContentCoreSpec in_core_spec)
{
	slim_pix pix;
	slim_int total_size, content_size, unsticky_avail_total_size, unsticky_avail_content_size;
	slim_bool result, sticked;
	THTTPL2CacheEntry *entry;

	if (iself->fBase.fLimitEntries == 0) {
		SLIM_ASSERT(TSpecList_Length(&iself->fBase.fList) == 0);
		return slim_false;
	}

	THTTPL2Cache_PurgeByExpires(iself);

	SLIM_ASSERT(in_core_spec != slim_nil);

	/* content is nil or content type is uncertain, do not cache it */
	if (in_core_spec == slim_nil ||
		TContentCoreSpec_Content(in_core_spec) == slim_nil ||
		TContentCoreSpec_ContentType(in_core_spec) == SLIM_MIME_UNCERTAIN)
		return slim_false;

	pix = THTTPL2Cache_Find(iself, in_key);
	if (pix != slim_pix_nil) {
		entry = TSpecList_LocateItem(&iself->fBase.fList, pix);
		sticked = (THTTPL2CacheEntry_Sticky(entry) > 0 ? slim_true : slim_false);
		TSpecList_UnlocateItem(&iself->fBase.fList, pix);
		if (!sticked) {
			THTTPL2Cache_Delete(iself, pix);
			pix = slim_pix_nil;
		}
	}

	if (pix != slim_pix_nil || TContentCoreSpec_IsDeleteASAP(in_core_spec))
		return slim_false;

	THTTP_CACHE_DP(&iself->fBase, ("[L2] Write"));
	THTTP_CACHE_DP_URL(&iself->fBase, in_key->fURL);

	total_size = THTTPL2Cache_GetEntrySizeByCoreSpec(iself, in_key, in_core_spec, slim_nil, slim_nil, &content_size);
	unsticky_avail_total_size = iself->fBase.fLimitTotalSize
		- THTTPL2Cache_GetTotalSize(iself, slim_false /*with info*/, slim_true);
	unsticky_avail_content_size = iself->fBase.fLimitContentSize
		- THTTPL2Cache_GetTotalSize(iself, slim_true /*content*/, slim_true);

	if ((unsticky_avail_total_size >= total_size) && (unsticky_avail_content_size >= content_size)) {
		/* this level cache is big enough to Write entry, Write entry in this level */
		THTTP_CACHE_DP(&iself->fBase, ("[L2] \tpurge LRU entry to make enough space"));
		THTTPL2Cache_PurgeBySize(iself, iself->fBase.fLimitTotalSize - total_size, iself->fBase.fLimitContentSize - content_size);
		/* strore entry as most recently used */
#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
		if(!gInMemCrisisHandling)
		{
#endif /* STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP */
		result = THTTPL2Cache_WriteX(iself, in_key, in_core_spec);
#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
		}
		else
		{
			result = slim_false;
		}
#endif /* STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP */
		SLIM_ASSERT(iself->fBase.fLimitTotalSize >= THTTPL2Cache_GetTotalSize(iself, slim_false, slim_false));
		SLIM_ASSERT(iself->fBase.fLimitContentSize >= THTTPL2Cache_GetTotalSize(iself, slim_true, slim_false));
	} else {
		/* no space */
		THTTP_CACHE_DP(&iself->fBase, ("[L2] \tNo space in cache, dispose it"));
		result = slim_false;
	}

	/* check entry count */
	THTTPL2Cache_PurgeByEntries(iself);
	SLIM_ASSERT(TSpecList_Length(&iself->fBase.fList) <= iself->fBase.fLimitEntries);

	return result;
}

/*
	This function delete FAT file and all cached content files in the fDirName. 

	This function returns

		SLIM_E_OK if any file is deleted or no files are not found.
		-1 if fail to delete.
*/
static slim_int
L2FileDeleteAll(THTTPL2Cache *self)
{
	/* sample code for delete all files

	slim_char *fat_name, *dir_name, *ext_name;

	SLIM_ASSERT(self->fFatName != slim_nil);
	SLIM_ASSERT(self->fDirName != slim_nil);
	SLIM_ASSERT(self->fExtName != slim_nil);

	fat_name = TString_Lock(self->fFatName);
	dir_name = TString_Lock(self->fDirName);
	ext_name = TString_Lock(self->fExtName);
	
	delete dir/ * files related L2 cahce here.... 1)

	TString_Unlock(self->fDirName);
	TString_Unlock(self->fExtName);
	TString_Unlock(self->fFatName);

	1) a space between dir/ and * for avoiding confusing C compiler.

	*/

	return SLIM_E_OK;
}

static void THTTPL2Cache_Finalize(THTTPL2Cache *iself);

static slim_bool
THTTPL2Cache_Initialize(THTTPL2Cache *iself, 
						slim_int in_limit_entries, slim_int in_limit_total_size, slim_int in_limit_content_size)
{
	slim_bool result;

	SLIM_ASSERT(iself);

	result = THTTPCache_BaseInitialize(&iself->fBase, sizeof(THTTPL2CacheEntry),
		in_limit_entries, in_limit_total_size, in_limit_content_size);
	if (!result)
		return slim_false;

	iself->fRoundUpUnit = SLIM_HTTP_L2CACHE_DEFAULT_ROUND_UP_UNIT;
	iself->fDelimiter = SLIM_HTTP_L2CACHE_DEFAULT_DELIMITER;
	iself->fStart = slim_false;
	iself->fNeedSyncCacheInfo = slim_false;
	iself->fFatName = slim_nil;
	iself->fDirName = slim_nil;
	iself->fExtName = slim_nil;
	iself->fDirNameLen = 0;

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
	iself->fExtName = String_NewCS(SLIM_HTTP_L2CACHE_DEFAULT_EXT_NAME);
	SLIM_FROM_POP();
	if (!iself->fExtName)
		goto nomemory;

	/* file manipulation function */
	/* Ugh!:
		no files are deleted by default fFileDeleteAllProc.
		need to implement a function and set a pointer to the function if you want */
	iself->fFileOpenProc = slimFileOpenPeer;
	iself->fFileCloseProc = slimFileClosePeer;
	iself->fFileReadProc = slimFileReadPeer;
	iself->fFileWriteProc = slimFileWritePeer;
	iself->fFileDeleteProc = slimFileDeletePeer;
	iself->fFileDeleteAllProc = L2FileDeleteAll;

#ifdef SLIM_CONFIG_HTTP_CACHE_DEBUG
	iself->fBase.fName = SLIM_T("L2");
#endif /* SLIM_CONFIG_HTTP_CACHE_DEBUG */

	return slim_true;

nomemory:
	THTTPL2Cache_Finalize(iself);
	return slim_false;
}

static void
THTTPL2Cache_Finalize(THTTPL2Cache *iself)
{
	SLIM_ASSERT(iself);
	if (iself->fFatName)
		TString_Delete(iself->fFatName);
	if (iself->fDirName)
		TString_Delete(iself->fDirName);
	if (iself->fExtName)
		TString_Delete(iself->fExtName);
	iself->fFatName = slim_nil;
	iself->fDirName = slim_nil;
	iself->fExtName = slim_nil;
	iself->fDirNameLen = 0;
	THTTPCache_BaseFinalize(&iself->fBase);
}

static void
THTTPL2Cache_UpdateEntry(THTTPL2Cache *iself, THTTPCacheKey *in_key, TContentCoreSpec in_core_spec)
{
	slim_pix pix;
	THTTPL2CacheEntry *entry;

	if (iself == slim_nil)
		return;

	pix = THTTPL2Cache_Find(iself, in_key);
	if (pix == slim_pix_nil)
		return;

	entry = TSpecList_LockItem(&iself->fBase.fList, pix);
	if (THTTPL2CacheEntry_Sticky(entry) == 0 &&
		(TContentCoreSpec_IsMemoryOnly(in_core_spec) || TContentCoreSpec_IsForwardLock(in_core_spec))) {
		TSpecList_UnlockItem(&iself->fBase.fList, pix);
		THTTPL2Cache_Delete(iself, pix);
		return;
	}
	THTTPL2CacheEntry_UpdateInfo(entry, in_core_spec);
	TSpecList_UnlockItem(&iself->fBase.fList, pix);

	TSpecList_ChainFirst(&iself->fBase.fList, pix);

	iself->fNeedSyncCacheInfo = slim_true;
	THTTP_CACHE_NTFY(&iself->fBase, CACHE_NTFY_MOD, pix);
}

static slim_bool
THTTPL2Cache_CheckFileExistance(THTTPL2Cache *iself, slim_pix in_pix)
{
	slim_char *name;
	slim_int fd;
	TString file_name;
	THTTPL2CacheEntry *entry;

	SLIM_ASSERT(in_pix != slim_pix_nil);

	entry = TSpecList_LocateItem(&iself->fBase.fList, in_pix);
	file_name = entry->fFileName;
	TSpecList_UnlocateItem(&iself->fBase.fList, in_pix);

	if (file_name == slim_nil) {
		return slim_false;
	}

	/*
	 * Ugh!: We can use iself->fFileOpenProc (= slimFileOpenPeer) to check
	 * Ugh!: whether a dat file exists in a cache dir or not.
	 * Ugh!: But, from the viewpoint of performance, we should add a file 
	 * Ugh!: existance checking virtual method to THTTPL2Cache and use it.
	 */

	name = TString_Lock(file_name);
	SLIM_LOG_FUNCENTER(L2CacheFile, Open, 0, ("readopen %s", name));
	fd = (*iself->fFileOpenProc)(name, SLIM_STREAM_READ);
	SLIM_LOG_FUNCEXIT(("ret=%d", fd));
	TString_Unlock(file_name);

	if (fd == -1) {
		return slim_false;
	}

	SLIM_LOG_FUNCENTER(L2CacheFile, Close, fd, (""));
	(*iself->fFileCloseProc)(fd);
	SLIM_LOG_FUNCEXIT((""));

	return slim_true;
}

#else
#define THTTPL2Cache_SyncCacheInfo(iself) (slim_false)
#define THTTPL2Cache_Initialize(iself, limit_entries, limit_total_size, limit_content_size) (slim_true)
#define THTTPL2Cache_Finalize(iself) ((void)0)
#define THTTPL2Cache_UpdateEntry(iself, in_key, in_core_spec) ((void)0)
#endif /* SLIM_CONFIG_USE_L2CACHE */


/*============================
	HTTP Redirect URL Cache
 ============================*/

/*-------------------------------
	THTTPRedirectURLCacheEntry
 -------------------------------*/

static void
THTTPRedirectURLCacheEntry_Tidy(THTTPRedirectURLCacheEntry *iself, slim_bool in_new)
{
	SLIM_ENTER(THTTPRedirectURLCacheEntry_Tidy);

	if (!in_new) {
		if (iself->fURL)
			TURLString_Delete(iself->fURL);
		if (iself->fOriginalURL)
			TURLString_Delete(iself->fOriginalURL);
	}

	iself->fHashNext = (slim_opaque)slim_pix_nil;
	iself->fURL = slim_nil;
	iself->fOriginalURL = slim_nil;
}


/*-------------------------
	THTTPRedirectURLList
 -------------------------*/

static slim_opaque
THTTPRedirectURLCacheHash_GetHashKey(void *in_located_item)
{
	SLIM_ENTER(THTTPRedirectURLCacheHash_GetHashKey);

	return (slim_opaque)in_located_item;
}

static slim_int
THTTPRedirectURLCacheHash_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	THTTPRedirectURLCacheEntry *entry;

	SLIM_ENTER(THTTPRedirectURLCacheHash_ItemHash);

	entry = (THTTPRedirectURLCacheEntry *)in_item_key;
	return TURLString_Hash(entry->fOriginalURL);
}

static slim_int
THTTPRedirectURLCacheHash_ExtHash(slim_opaque in_ext_key)
{
	SLIM_ENTER(THTTPRedirectURLCacheHash_ExtHash);

	return TURLString_Hash((TURLString)in_ext_key);
}

static slim_bool
THTTPRedirectURLCacheHash_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, 
									slim_int in_full_hash)
{
	THTTPRedirectURLCacheEntry *entry;

	SLIM_ENTER(THTTPRedirectURLCacheHash_HashEqual);

	entry = (THTTPRedirectURLCacheEntry *)in_item_key;
	return TURLString_EqualUS(entry->fOriginalURL, (TURLString)in_ext_key);
}

static void *
THTTPRedirectURLCacheHash_HashLock(slim_opaque in_item_coll, slim_opaque in_item)
{
	SLIM_ENTER(THTTPRedirectURLCacheHash_HashLock);

	return TSpecList_LocateItem((TSpecList *)in_item_coll, (slim_pix)in_item);
}

static void
THTTPRedirectURLCacheHash_HashUnlock(slim_opaque in_item_coll, slim_opaque in_item)
{
	SLIM_ENTER(THTTPRedirectURLCacheHash_HashUnlock);

	TSpecList_UnlocateItem((TSpecList *)in_item_coll, (slim_pix)in_item);
}

static slim_bool
THTTPRedirectURLCacheHash_Insert(THash *iself, slim_pix in_pix, THTTPRedirectURLCacheEntry *in_entry)
{
	slim_int hash;

	SLIM_ENTER(THTTPRedirectURLCacheHash_Insert);

	if (THash_Find1(iself, (slim_opaque)(in_entry->fOriginalURL), &hash)) {
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	THash_Insert1(iself, (slim_opaque)in_pix, in_entry, hash);
	return slim_true;
}

#define THTTPRedirectURLCacheHash_Remove(iself, pix)	THash_Remove1(iself, (slim_opaque)pix)
#define THTTPRedirectURLCacheHash_Find(iself, url)		((slim_pix)THash_Find1(iself, (slim_opaque)url, slim_nil))


/*--------------------------
	THTTPRedirectURLCache
 --------------------------*/

static slim_bool
THTTPRedirectURLCache_Initialize(THTTPRedirectURLCache *iself, slim_int in_limits)
{
	SLIM_ENTER(THTTPRedirectURLCache_Initialize);

	if (!TSpecList_Initialize(&iself->fList, sizeof(THTTPRedirectURLCacheEntry)))
		return slim_false;

	iself->fLimits = in_limits;

	THash_Initialize(
		&iself->fHash, SLIM_HTTP_CACHE_HASHSIZE, 
		SLIM_OFFSETOF(THTTPRedirectURLCacheEntry, fHashNext), 
		(slim_opaque)&iself->fList, slim_nil, 
		THTTPRedirectURLCacheHash_GetHashKey, THTTPRedirectURLCacheHash_ItemHash, 
		THTTPRedirectURLCacheHash_ExtHash, THTTPRedirectURLCacheHash_HashEqual, 
		THTTPRedirectURLCacheHash_HashLock, THTTPRedirectURLCacheHash_HashUnlock, 
		&iself->fHashTable[0]);

	return slim_true;
}

static void
THTTPRedirectURLCache_TidyEntry(THTTPRedirectURLCache *iself, slim_pix in_pix)
{
	THTTPRedirectURLCacheEntry *entry;

	SLIM_ENTER(THTTPRedirectURLCache_TidyEntry);

	entry = TSpecList_LocateItem(&iself->fList, in_pix);
	THTTPRedirectURLCacheEntry_Tidy(entry, slim_false);
	TSpecList_UnlocateItem(&iself->fList, in_pix);
}

static void
THTTPRedirectURLCache_MakeEmpty(THTTPRedirectURLCache *iself)
{
	slim_pix pix;

	SLIM_ENTER(THTTPRedirectURLCache_MakeEmpty);

	pix = TSpecList_First(&iself->fList);

	while (pix != slim_pix_nil) {
		THTTPRedirectURLCacheHash_Remove(&iself->fHash, pix);
		THTTPRedirectURLCache_TidyEntry(iself, pix);
		pix = TSpecList_Next(&iself->fList, pix);
	}

	TSpecList_MakeEmpty(&iself->fList);
}

static void
THTTPRedirectURLCache_Finalize(THTTPRedirectURLCache *iself)
{
	SLIM_ENTER(THTTPRedirectURLCache_Finalize);

	THTTPRedirectURLCache_MakeEmpty(iself);

	THash_Finalize(&iself->fHash);
	TSpecList_Finalize(&iself->fList);
}

static void
THTTPRedirectURLCache_Remove(THTTPRedirectURLCache *iself, slim_pix in_pix)
{
	SLIM_ENTER(THTTPRedirectURLCache_Remove);

	THTTPRedirectURLCacheHash_Remove(&iself->fHash, in_pix);
	THTTPRedirectURLCache_TidyEntry(iself, in_pix);
	TSpecList_Remove(&iself->fList, in_pix);
}

static slim_pix
THTTPRedirectURLCache_FindEntry(THTTPRedirectURLCache *iself, TURLString in_url, TURLString *out_url)
{
	slim_pix pix;
	TURLString url;
	THTTPRedirectURLCacheEntry *entry;

	SLIM_ENTER(THTTPRedirectURLCache_FindEntry);

	pix = THTTPRedirectURLCacheHash_Find(&iself->fHash, in_url);
	if (pix != slim_pix_nil) {
		entry = TSpecList_LocateItem(&iself->fList, pix);
		url = entry->fURL;
		TSpecList_UnlocateItem(&iself->fList, pix);
	} else {
		url = slim_nil;
	}

	if (out_url != slim_nil)
		*out_url = (pix != slim_pix_nil ? url : slim_nil);

	return pix;
}

static slim_pix
THTTPRedirectURLCache_Prepend(THTTPRedirectURLCache *iself, TURLString in_url, TURLString in_original_url)
{
	slim_pix pix;
	TURLString url;
	THTTPRedirectURLCacheEntry new_entry;

	SLIM_ENTER(THTTPRedirectURLCache_Prepend);

	pix =THTTPRedirectURLCache_FindEntry(iself, in_original_url, &url);
	if (pix) {
		if (TURLString_EqualUS(url, in_url)) {
			TSpecList_ChainFirst(&iself->fList, pix);
			return pix;
		}
		THTTPRedirectURLCache_Remove(iself, pix);
	}

	while (TSpecList_Length(&iself->fList) > 0 && TSpecList_Length(&iself->fList) >= iself->fLimits)
		THTTPRedirectURLCache_Remove(iself, TSpecList_Last(&iself->fList));

	if (iself->fLimits <= 0)
		return slim_pix_nil;

	THTTPRedirectURLCacheEntry_Tidy(&new_entry, slim_true);

#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(in_url != slim_nil && in_original_url != slim_nil);
#endif
	new_entry.fURL = URLString_NewUS(in_url);
	new_entry.fOriginalURL = URLString_NewUS(in_original_url);

#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (new_entry.fURL == slim_nil || new_entry.fOriginalURL == slim_nil)
		goto err;
#endif

	pix = TSpecList_Prepend(&iself->fList, &new_entry);
	if (pix == slim_pix_nil)
		goto err;

	if (!THTTPRedirectURLCacheHash_Insert(&iself->fHash, pix, &new_entry)) {
		TSpecList_Remove(&iself->fList, pix);
		goto err;
	}

	TSpecList_SetItem(&iself->fList, pix, &new_entry);

	return pix;

err:
	THTTPRedirectURLCacheEntry_Tidy(&new_entry, slim_false);
	return slim_pix_nil;
}

static TURLString
THTTPRedirectURLCache_Find(THTTPRedirectURLCache *iself, TURLString in_url)
{
	slim_pix pix;
	TURLString url;

	SLIM_ENTER(THTTPRedirectURLCache_Find);

	pix = THTTPRedirectURLCache_FindEntry(iself, in_url, &url);
	if (pix)
		TSpecList_ChainFirst(&iself->fList, pix);

	return url;
}


/*=======================
	HTTP Content Cache
 =======================*/

/*---------------------------
	THTTPContentCacheEntry
 ---------------------------*/

static void
THTTPContentCacheEntry_Tidy(THTTPContentCacheEntry *iself, slim_bool in_new)
{
	THTTPCacheEntry_Tidy(&iself->fBase, in_new);

	if (!in_new) {
		if (iself->fCoreSpec != slim_nil)
			TContentCoreSpec_Delete(iself->fCoreSpec);
	}

	iself->fUseCount = 1;
	iself->fCoreSpec = slim_nil;
}


/*----------------------
	THTTPContentCache
 ----------------------*/

slim_bool
THTTPContentCache_Initialize(THTTPContentCache *iself)
{
	slim_bool succeed;

	succeed = THTTPL1Cache_Initialize(
				&iself->fL1CacheInfo,
				SLIM_HTTP_CACHE_DEFAULT_L1_ENTRIES,
				SLIM_HTTP_CACHE_DEFAULT_L1_TOTAL_SIZE,
				SLIM_HTTP_CACHE_DEFAULT_L1_CONTENT_SIZE);
	if (!succeed)
		return slim_false;

	succeed = THTTPL2Cache_Initialize(
				&iself->fL2CacheInfo,
				SLIM_HTTP_CACHE_DEFAULT_L2_ENTRIES,
				SLIM_HTTP_CACHE_DEFAULT_L2_TOTAL_SIZE,
				SLIM_HTTP_CACHE_DEFAULT_L2_CONTENT_SIZE);
	if (!succeed)
		goto nomemory_1;

	/* content in memory */
	SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
	succeed = TBag_Initialize(&iself->fBag, sizeof(THTTPContentCacheEntry));
	SLIM_FROM_POP();
	if (!succeed)
		goto nomemory_2;

	/* redirect url cache */
	SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
	succeed = THTTPRedirectURLCache_Initialize(&iself->fRedirectURLCache, SLIM_HTTP_REDIRECTURLCACHE_LIMITS);
	SLIM_FROM_POP();
	if (!succeed)
		goto nomemory_3;

	/* cache start */
	if (!THTTPL1Cache_Start(&iself->fL1CacheInfo))
		goto nomemory_4;
#ifdef SLIM_CONFIG_USE_L2CACHE
	if (!THTTPL2Cache_Start(&iself->fL2CacheInfo)) {
		THTTPL1Cache_End(&iself->fL1CacheInfo);
		goto nomemory_4;
	}
#endif

	THash_Initialize(
		&iself->fHash, SLIM_HTTP_CACHE_HASHSIZE, 
		SLIM_OFFSETOF(THTTPCacheEntry, fHashNext), (slim_opaque)&iself->fBag, slim_nil, 
		slim_htcache_get_hash_key, slim_htcache_item_hash, slim_htcache_ext_hash, 
		slim_htcache_hash_equal, slim_htcache_hash_lock, slim_htcache_hash_unlock, &iself->fHashTable[0]);

#ifdef SLIM_CONFIG_HTTP_CACHE_DEBUG
#ifdef SLIM_CONFIG_HTTP_CACHE_DEBUG_PRINTF_INTERNAL
	iself->fPrintfProc = slimDebugPrintfPeer;
	iself->fNotifyProc = slimDebugPrintfPeer;
#else
	iself->fPrintfProc = slim_nil;
	iself->fNotifyProc = slim_nil;
#endif /* SLIM_CONFIG_HTTP_CACHE_DEBUG_PRINTF_INTERNAL */
#endif /* SLIM_CONFIG_HTTP_CACHE_DEBUG */	

	return slim_true;
	
 nomemory_4:
	THTTPRedirectURLCache_Finalize(&iself->fRedirectURLCache);
 nomemory_3:
	TBag_Finalize(&iself->fBag);
 nomemory_2:
	THTTPL2Cache_Finalize(&iself->fL2CacheInfo);
 nomemory_1:
	THTTPL1Cache_Finalize(&iself->fL1CacheInfo);
	return slim_false;
}

void
THTTPContentCache_Finalize(THTTPContentCache *iself)
{
	/* cache end */
	THTTPL1Cache_End(&iself->fL1CacheInfo);
#ifdef SLIM_CONFIG_USE_L2CACHE
	THTTPL2Cache_End(&iself->fL2CacheInfo);
#endif

	/* finalize */
	THTTPL1Cache_Finalize(&iself->fL1CacheInfo);
	THTTPL2Cache_Finalize(&iself->fL2CacheInfo);
	SLIM_ASSERT(iself->fBag.fItems == 0);
	TBag_Finalize(&iself->fBag);
	THTTPRedirectURLCache_Finalize(&iself->fRedirectURLCache);
	THash_Finalize(&iself->fHash);
}

void
THTTPContentCache_Restart(THTTPContentCache *iself)
{
	slim_bool clear;

	/* clear L1 entries */
	do {
		clear = THTTPContentCache_ClearL1LRUEntry(iself);
	} while (clear);

#ifdef SLIM_CONFIG_USE_L2CACHE
	{
		TSpecList *list;
		THTTPL2CacheEntry *entry;
		slim_pix pix, next;

		/* treat every L2 entries as not validated */
		list = &iself->fL2CacheInfo.fBase.fList;
		pix = TSpecList_First(list);
		while (pix) {
			next = TSpecList_Next(list, pix);
			entry = TSpecList_LocateItem(list, pix);
			THTTPCacheInfo_SetValidatedPerSession(&entry->fInfo, slim_false);
			TSpecList_UnlocateItem(list, pix);
			THTTP_CONTENT_CACHE_NTFY(&iself->fL2CacheInfo.fBase, CACHE_NTFY_MOD, pix);
			pix = next;
		}
		THTTPL2Cache_SyncCacheInfo(&iself->fL2CacheInfo);
	}
#endif
}

#ifdef SLIM_CONFIG_HTTP_CACHE_DEBUG
void
THTTPContentCache_SetDebugProc(THTTPContentCache *iself,
							   void (*in_printf_proc)(char *in_format, ...),
							   THTTPContentCache_NotifyProc in_notify_proc)
{
	iself->fPrintfProc = in_printf_proc;
	iself->fNotifyProc = in_notify_proc;
}
#endif /* SLIM_CONFIG_HTTP_CACHE_DEBUG */

void
THTTPContentCache_Delete(THTTPContentCache *iself, THTTPCacheKey *in_key)
{
	slim_pix pix;
	
	THTTP_CONTENT_CACHE_DP(iself, ("Delete:"));
	THTTP_CONTENT_CACHE_DP_URL(iself, in_key->fURL);

	pix = slim_htcache_hash_find(&iself->fHash, in_key);
	/* memory and L1 are exclusive */
	if (pix) {
		/* memory is used cannot be deleted */
	} else {
		pix = THTTPL1Cache_Find(&iself->fL1CacheInfo, in_key);
		if (pix != slim_pix_nil) {
			THTTPL1Cache_Delete(&iself->fL1CacheInfo, pix);
			THTTP_CONTENT_CACHE_DP(iself, ("\tdelete from L1 cache"));
		}
	}
#ifdef SLIM_CONFIG_USE_L2CACHE
	/* L2 includes memory and L1 */
	pix = THTTPL2Cache_Find(&iself->fL2CacheInfo, in_key);
	if (pix != slim_pix_nil) {
		THTTPL2Cache_Delete(&iself->fL2CacheInfo, pix);
		THTTP_CONTENT_CACHE_DP(iself, ("\tdelete from L2 cache"));
	}
#endif
}

slim_pix
THTTPContentCache_Find(THTTPContentCache *iself, slim_bool in_resolve_redirect_url, 
					   THTTPCacheKey *in_key, slim_int *out_cache_type)
{
	slim_pix pix;
	TURLString url;

	THTTP_CONTENT_CACHE_DP(iself, ("Find:"));
	THTTP_CONTENT_CACHE_DP_URL(iself, in_key->fURL);

	if (in_resolve_redirect_url) {
		url = THTTPRedirectURLCache_Find(&iself->fRedirectURLCache, in_key->fURL);
		if (url != slim_nil)
			in_key->fURL = url;	/* replace */
	}

	pix = slim_htcache_hash_find(&iself->fHash, in_key);
	if (pix != slim_pix_nil) {
		/* THash_Find will find the newest one in memory */
		THTTP_CONTENT_CACHE_DP(iself, ("\tFound in memory"));
		*out_cache_type = SLIM_HTTP_CACHE_TYPE_MEMORY;
		return pix;
	}

	pix = THTTPL1Cache_Find(&iself->fL1CacheInfo, in_key);
	if (pix != slim_pix_nil) {
		THTTP_CONTENT_CACHE_DP(iself, ("\tFound in L1 cache"));
		*out_cache_type = SLIM_HTTP_CACHE_TYPE_L1;
		return pix;
	}
#ifdef SLIM_CONFIG_USE_L2CACHE
	pix = THTTPL2Cache_Find(&iself->fL2CacheInfo, in_key);
	if (pix != slim_pix_nil) {
		THTTP_CONTENT_CACHE_DP(iself, ("\tFound in L2 cache"));
		*out_cache_type = SLIM_HTTP_CACHE_TYPE_L2;
		return pix;
	}
#endif
	THTTP_CONTENT_CACHE_DP(iself, ("\tNot Found"));
	return slim_pix_nil;
}

void
THTTPContentCache_GetCoreSpecInfo(THTTPContentCache *iself, slim_int in_cache_type, slim_pix in_pix,
								  TContentCoreSpecInfo *out_info)
{
	THTTPContentCacheEntry entry;
	TContentCoreSpec core_spec;

	SLIM_ASSERT(in_pix != slim_pix_nil);

	switch (in_cache_type) {
	case SLIM_HTTP_CACHE_TYPE_MEMORY:
		TBag_GetSpec(&iself->fBag, in_pix, &entry);
		core_spec = entry.fCoreSpec;
		TContentCoreSpec_GetCoreSpecInfo(core_spec, out_info);
		break;
	case SLIM_HTTP_CACHE_TYPE_L1:
		THTTPL1Cache_GetInfo(&iself->fL1CacheInfo, in_pix, out_info);
		break;
#ifdef SLIM_CONFIG_USE_L2CACHE
	case SLIM_HTTP_CACHE_TYPE_L2:
		THTTPL2Cache_GetInfo(&iself->fL2CacheInfo, in_pix, out_info);
		break;
#endif
	}
}

slim_int
THTTPContentCache_Realize(THTTPContentCache *iself, THTTPCacheKey *in_key,
						  slim_pix *out_pix, TContentSpec out_spec, slim_bool in_resolve_redirect_url)
{
	slim_pix pix;
	slim_int result;
	TURLString url = slim_nil;
	TContentCoreSpec core_spec;
	THTTPContentCacheEntry entry;

	SLIM_ASSERT(out_pix != slim_nil);

	*out_pix = slim_pix_nil;

	if (in_resolve_redirect_url) {
		url = THTTPRedirectURLCache_Find(&iself->fRedirectURLCache, in_key->fURL);
		if (url != slim_nil)
			in_key->fURL = url;	/* replace */
	}

	if (!THTTPContentCache_Stick(iself, in_key, -1, in_resolve_redirect_url)) {
		/* Maybe a file related to the cached content was removed from a cache dir */
		return SLIM_E_NOTFOUND;
	}

	THTTPContentCacheEntry_Tidy(&entry, slim_true);

	if (!THTTPCacheKey_DeepCopy(&entry.fBase.fKey, in_key))
		return SLIM_E_NOMEM;

	result = SLIM_E_NOTFOUND;
	pix = THTTPL1Cache_Find(&iself->fL1CacheInfo, in_key);
	if (pix != slim_pix_nil) {
		result = THTTPL1Cache_Read(&iself->fL1CacheInfo, pix, &entry.fCoreSpec);
	} else {
#ifdef SLIM_CONFIG_USE_L2CACHE
		pix = THTTPL2Cache_Find(&iself->fL2CacheInfo, in_key);
		if (pix != slim_pix_nil) {
			result = THTTPL2Cache_Read(&iself->fL2CacheInfo, pix, &entry.fCoreSpec);
			if (result == SLIM_E_NOTFOUND) {
				/*
				 * There is a cache entry, but no dat file.
				 * Remove the cache entry.
				 */
				THTTPL2Cache_Delete(&iself->fL2CacheInfo, pix);
			}
		}
#endif
	}
	if (result != SLIM_E_OK) {
		THTTP_CONTENT_CACHE_DP(iself, ("Realize: No Content in Cache"));
		THTTP_CONTENT_CACHE_DP_URL(iself, in_key->fURL);
		THTTPContentCacheEntry_Tidy(&entry, slim_false);
		return result;
	}

	THTTP_CONTENT_CACHE_DP(iself, ("Realize: realize from cache into memory"));
	THTTP_CONTENT_CACHE_DP_URL(iself, in_key->fURL);

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
	pix = TBag_NewItem(&iself->fBag);
	SLIM_FROM_POP();
	if (pix == slim_pix_nil) {
		THTTPContentCacheEntry_Tidy(&entry, slim_false);
		return SLIM_E_NOMEM;
	}

	slim_htcache_hash_insert(&iself->fHash, pix, &entry.fBase, slim_false);
	TBag_SetSpec(&iself->fBag, pix, &entry);
	THTTP_CONTENT_CACHE_NTFY(iself, CACHE_NTFY_ADD, pix);

	*out_pix = pix;

	if (out_spec != slim_nil) {
		if (url)
			TContentSpec_SetURLByRedirect(out_spec, URLString_NewUS(url));
		core_spec = TContentCoreSpec_Copy(entry.fCoreSpec);
		TContentSpec_ChangeCoreSpec(out_spec, core_spec);
	}

	return SLIM_E_OK;
}

slim_pix
THTTPContentCache_Write(THTTPContentCache *iself, TContentSpec in_spec)
{
	slim_pix pix;
	THTTPContentCacheEntry entry;

	THTTPContentCacheEntry_Tidy(&entry, slim_true);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(TContentSpec_URL(in_spec) != slim_nil);
#endif
	entry.fBase.fKey.fURL = URLString_NewUS(TContentSpec_URL(in_spec));
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (entry.fBase.fKey.fURL == slim_nil)
		goto err;
#endif
	entry.fBase.fKey.fMethod = TContentSpec_Method(in_spec);
	if (TContentSpec_PostData(in_spec) != slim_nil) {
		entry.fBase.fKey.fPostData = TPostData_Duplicate(TContentSpec_PostData(in_spec));
		if (entry.fBase.fKey.fPostData == slim_nil)
			goto err;
	}

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
	pix = TBag_NewItem(&iself->fBag);
	SLIM_FROM_POP();
	if (pix == slim_pix_nil)
		goto err;

	entry.fCoreSpec = TContentCoreSpec_Copy(TContentSpec_CoreSpec(in_spec));

	slim_htcache_hash_insert(&iself->fHash, pix, &entry.fBase, slim_false);
	TBag_SetSpec(&iself->fBag, pix, &entry);
	THTTP_CONTENT_CACHE_NTFY(iself, CACHE_NTFY_ADD, pix);
	THTTP_CONTENT_CACHE_DP(iself, ("Write: Put this Content in memory"));
	if (TContentSpec_IsPartial(in_spec))
		THTTP_CONTENT_CACHE_DP(iself, ("Write: This content is partial and able to get via byte-range request"));

	return pix;

err:
	THTTPContentCacheEntry_Tidy(&entry, slim_false);
	return slim_pix_nil;
}

slim_pix
THTTPContentCache_PrependRedirectURL(THTTPContentCache *iself, TURLString in_url, TURLString in_original_url)
{
	SLIM_ENTER(THTTPContentCache_PrependRedirectURL);

	return THTTPRedirectURLCache_Prepend(&iself->fRedirectURLCache, in_url, in_original_url);
}

void
THTTPContentCache_RemoveRedirectURL(THTTPContentCache *iself, TURLString in_url)
{
	slim_pix pix;

	SLIM_ENTER(THTTPContentCache_RemoveRedirectURL);

	SLIM_ASSERT(in_url != slim_nil);

	pix = THTTPRedirectURLCache_FindEntry(&iself->fRedirectURLCache, in_url, slim_nil);
	if (pix != slim_pix_nil)
		THTTPRedirectURLCache_Remove(&iself->fRedirectURLCache, pix);
}

void
THTTPContentCache_Read(THTTPContentCache *iself, slim_pix in_pix, TContentSpec out_spec, slim_bool in_resolve_redirect_url)
{
	THTTPContentCacheEntry *entry;
	TContentCoreSpec core_spec;
	TURLString url;

	SLIM_ASSERT(in_pix != slim_pix_nil);
	SLIM_ASSERT(out_spec != slim_nil);

	entry = TBag_LocateItem(&iself->fBag, in_pix);
	url = entry->fBase.fKey.fURL;
	SLIM_ASSERT(entry->fCoreSpec != slim_nil);
	core_spec = TContentCoreSpec_Copy(entry->fCoreSpec);
	TBag_UnlocateItem(&iself->fBag, in_pix);

	TContentSpec_ChangeCoreSpec(out_spec, core_spec);
	if (in_resolve_redirect_url) {
		if (!TURLString_EqualUS(TContentSpec_URL(out_spec), url))
			TContentSpec_SetURLByRedirect(out_spec, URLString_NewUS(url));
	}
}

slim_int
THTTPContentCache_Use(THTTPContentCache *iself, slim_pix in_pix, slim_int in_use)
{
	slim_int result;
	THTTPContentCacheEntry *entry;

	entry = TBag_LockItem(&iself->fBag, in_pix);
	result = entry->fUseCount = entry->fUseCount + in_use;

	SLIM_ASSERT(0 <= result);
	
	THTTP_CONTENT_CACHE_DP(iself, ("Use: count = %d", result));
	if (result <= 0) {
		/* delete from memory and purge to cache, if necessary */
		slim_htcache_hash_remove(&iself->fHash, in_pix);
		THTTP_CONTENT_CACHE_DP(iself, ("Use: Write back to memory cache"));
		THTTPL1Cache_Write(&iself->fL1CacheInfo, &entry->fBase.fKey, entry->fCoreSpec);
		THTTPContentCacheEntry_Tidy(entry, slim_false);
		TBag_UnlockItem(&iself->fBag, in_pix);
		TBag_Remove(&iself->fBag, in_pix);
		THTTP_CONTENT_CACHE_NTFY(iself, CACHE_NTFY_DEL, in_pix);
	} else {
		TBag_UnlockItem(&iself->fBag, in_pix);
		THTTP_CONTENT_CACHE_NTFY(iself, CACHE_NTFY_MOD, in_pix);
	}
	return result;
}

slim_bool
THTTPContentCache_Stick(THTTPContentCache *iself, THTTPCacheKey *in_key, slim_int in_stick, 
						slim_bool in_resolve_redirect_url)
{
	slim_pix pix;
	TURLString url;
#ifdef SLIM_CONFIG_USE_L2CACHE
	slim_bool flag_pix_deleted;
#endif

	THTTP_CONTENT_CACHE_DP(iself, ("Stick: %d", in_stick));
	THTTP_CONTENT_CACHE_DP_URL(iself, in_key->fURL);

	if (in_resolve_redirect_url) {
		url = THTTPRedirectURLCache_Find(&iself->fRedirectURLCache, in_key->fURL);
		if (url != slim_nil)
			in_key->fURL = url;	/* replace */
	}

	pix = THTTPL1Cache_Find(&iself->fL1CacheInfo, in_key);
	if (pix != slim_pix_nil) {
		THTTPL1Cache_Stick(&iself->fL1CacheInfo, pix, in_stick);
		THTTP_CACHE_NTFY(&iself->fL1CacheInfo.fBase, CACHE_NTFY_MOD, pix);
		return slim_true;
	}

#ifdef SLIM_CONFIG_USE_L2CACHE
	pix = THTTPL2Cache_Find(&iself->fL2CacheInfo, in_key);
	if (pix != slim_pix_nil) {
		if (THTTPL2Cache_CheckFileExistance(&iself->fL2CacheInfo, pix)) {
			THTTPL2Cache_Stick(&iself->fL2CacheInfo, pix, in_stick, &flag_pix_deleted);
			if (!flag_pix_deleted) {
				THTTP_CACHE_NTFY(&iself->fL2CacheInfo.fBase, CACHE_NTFY_MOD, pix);
			}
			return slim_true;
		}
		flag_pix_deleted = slim_false;
		if (in_stick < 0) {
			THTTPL2Cache_Stick(&iself->fL2CacheInfo, pix, in_stick, &flag_pix_deleted);
			if (!flag_pix_deleted) {
				THTTP_CACHE_NTFY(&iself->fL2CacheInfo.fBase, CACHE_NTFY_MOD, pix);
			}
		}
		if (!flag_pix_deleted) {
			THTTPL2Cache_Delete(&iself->fL2CacheInfo, pix);
		}
	}
#endif

	return slim_false;
}

slim_bool
THTTPContentCache_MakePersistent(THTTPContentCache *iself, slim_pix in_pix)
{
#ifdef SLIM_CONFIG_USE_L2CACHE
	THTTPContentCacheEntry entry;

	SLIM_ASSERT(in_pix != slim_pix_nil);

	THTTP_CONTENT_CACHE_DP(iself, ("MakePersistent: Write back to persistent cache"));

	TBag_GetSpec(&iself->fBag, in_pix, &entry);
	return THTTPL2Cache_Write(&iself->fL2CacheInfo, &entry.fBase.fKey, entry.fCoreSpec);
#else
	return slim_false;
#endif
}

void
THTTPContentCache_UpdatePersistentContent(THTTPContentCache *iself, slim_pix in_pix)
{
	THTTPContentCacheEntry entry;

	TBag_GetSpec(&iself->fBag, in_pix, &entry);
	THTTPL2Cache_UpdateEntry(
		&iself->fL2CacheInfo, THTTPCacheEntry_Key(&entry.fBase), entry.fCoreSpec);
}

void
THTTPContentCache_SyncL2CacheInfo(THTTPContentCache *iself)
{

	if (THTTPL2Cache_SyncCacheInfo(&iself->fL2CacheInfo)) {
		THTTP_CONTENT_CACHE_DP(iself, ("SyncL2CacheInfo: sync l2 cache info"));
	}
}

void
THTTPContentCache_SetLimitSize(THTTPContentCache *iself, 
							   slim_int *inout_l1_entries,
							   slim_int *inout_l1_total_size, slim_int *inout_l1_content_size,
							   slim_int *inout_l2_entries,
							   slim_int *inout_l2_total_size, slim_int *inout_l2_content_size)
{
	THTTP_CONTENT_CACHE_DP(iself, ("SetLimitSize: L1Entries %d, L1TotalSize %d, L1ContentSize %d,"
												 "L2Entries %d, L2TotalSize %d, L2ContentSize %d",
								   *inout_l1_entries, *inout_l1_total_size, *inout_l1_content_size,
								   *inout_l2_entries, *inout_l2_total_size, *inout_l1_content_size));
	THTTP_CACHE_DP(iself, ("[L1] SetLimitSize entries = %d , total size = %d, content size = %d",
						   inout_l1_entries, inout_l1_total_size, inout_l1_content_size));
	if (THTTPCache_SetLimitSize(&iself->fL1CacheInfo.fBase, inout_l1_entries, inout_l1_total_size, inout_l1_content_size)) {
		/* new limit size is not big enough to Write entry, purge unsticky LRU entry */
		THTTPL1Cache_PurgeByExpires(&iself->fL1CacheInfo);
		THTTPL1Cache_PurgeByEntries(&iself->fL1CacheInfo);
		THTTPL1Cache_PurgeBySize(&iself->fL1CacheInfo,
			iself->fL1CacheInfo.fBase.fLimitTotalSize, iself->fL1CacheInfo.fBase.fLimitContentSize);
	}
#ifdef SLIM_CONFIG_USE_L2CACHE
	THTTP_CACHE_DP(iself, ("[L2] SetLimitSize entries = %d , total size = %d, content size = %d",
						   inout_l2_entries, inout_l2_total_size, inout_l2_content_size));
	if (THTTPCache_SetLimitSize(&iself->fL2CacheInfo.fBase, inout_l2_entries, inout_l2_total_size, inout_l2_content_size)) {
		/* new limit size is not big enough to Write entry, purge unsticky LRU entry */
		THTTPL2Cache_PurgeByExpires(&iself->fL2CacheInfo);
		THTTPL2Cache_PurgeByEntries(&iself->fL2CacheInfo);
		THTTPL2Cache_PurgeBySize(&iself->fL2CacheInfo,
			iself->fL2CacheInfo.fBase.fLimitTotalSize, iself->fL2CacheInfo.fBase.fLimitContentSize);
		/* sync l2 cache info */
		THTTPL2Cache_SyncCacheInfo(&iself->fL2CacheInfo);
	}
#endif
}

slim_bool
THTTPContentCache_ClearL1LRUEntry(THTTPContentCache *iself)
{
	slim_pix pix;

	pix = THTTPL1Cache_GetUnstickyLRU(&iself->fL1CacheInfo);
	if (!pix) {
		return slim_false;
	}
	THTTPL1Cache_Delete(&iself->fL1CacheInfo, pix);
	return slim_true;
}

slim_bool
THTTPContentCache_Clear(THTTPContentCache *iself, slim_bool in_no_memory_allocate)
{
	slim_bool result;

	THTTPRedirectURLCache_MakeEmpty(&iself->fRedirectURLCache);

	/* return memory is freed or not */
	THTTP_CONTENT_CACHE_DP(iself, ("Clear: Clear L1, L2 cache"));
	result = THTTPL1Cache_Clear(&iself->fL1CacheInfo, slim_false /* do not clear sticky */);
#ifdef SLIM_CONFIG_USE_L2CACHE
	if (!in_no_memory_allocate) {
		/* L2 Cache clear may allocate memory */
		result = result || THTTPL2Cache_Clear(&iself->fL2CacheInfo, slim_false /* do not clear sticky */);
	}
#endif
	return result;
}

slim_bool
THTTPContentCache_ClearL1(THTTPContentCache *iself, slim_bool in_all)
{
	SLIM_ENTER(THTTPContentCache_ClearL1);

	THTTPRedirectURLCache_MakeEmpty(&iself->fRedirectURLCache);
	return THTTPL1Cache_Clear(&iself->fL1CacheInfo, in_all);
}

/*
	don't call this function when memory crisis occurs.
	because this function allocates memory.
*/
slim_bool
THTTPContentCache_ClearL2(THTTPContentCache *iself, slim_bool in_all)
{
	SLIM_ENTER(THTTPContentCache_ClearL2);

	THTTPRedirectURLCache_MakeEmpty(&iself->fRedirectURLCache);
#ifdef SLIM_CONFIG_USE_L2CACHE
	return THTTPL2Cache_Clear(&iself->fL2CacheInfo, in_all);
#else
	return slim_true;
#endif
}

/* change L2 directory */
slim_int
THTTPContentCache_ChangeL2CacheDir(THTTPContentCache *iself, slim_char *in_dir_name, slim_int in_dir_len)
{
#ifdef SLIM_CONFIG_USE_L2CACHE
	THTTPL2CacheEntry *pEntry;
	THTTPL2Cache *l2cache;
	TSpecList *list;
	TListVisit visit;
	slim_bool can_change;
	TString dir_name, fat_name;
	TStringFormatCookie cookie;

	if (!iself)
		return SLIM_E_GENERIC;

	/* fulush FAT to disk */
	l2cache = &iself->fL2CacheInfo;
	list = &iself->fL2CacheInfo.fBase.fList;
	if (!l2cache->fStart || !in_dir_name || in_dir_len <= 0)
		return SLIM_E_GENERIC;
	/* check sticky */
	can_change = slim_true;
	if (TSpecList_BeginVisit(list, slim_pix_nil, &visit)) {
		pEntry = TSpecList_VisitFirst(list, &visit);
		while (pEntry) {
			can_change &= (pEntry->fBase.fSticky == 0); 
			pEntry = TSpecList_VisitNext(list, &visit);
		}
		TSpecList_EndVisit(list, &visit);
	}
	if (!can_change)
		return SLIM_E_WOULDBLOCK;

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
	dir_name = String_NewSS(in_dir_name, in_dir_len);
	SLIM_FROM_POP();
	if (!dir_name)
		return SLIM_E_NOMEM;

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_HTTP_CACHE);
	fat_name = String_NewTS(dir_name);
	SLIM_FROM_POP();
	if (!fat_name) {
		TString_Delete(dir_name);
		return SLIM_E_NOMEM;
	}
	TString_ContinueFormat(fat_name, &cookie, in_dir_len);
	can_change &= TString_FormatSS(fat_name, &cookie, &l2cache->fDelimiter, 1);
	can_change &= TString_FormatCS(fat_name, &cookie, SLIM_HTTP_L2CACHE_DEFAULT_FAT_NAME);
	TString_EndFormat(fat_name, &cookie);
	if (!can_change) {
		TString_Delete(dir_name);
		TString_Delete(fat_name);
		return SLIM_E_NOMEM;
	}

	THTTPL2Cache_End(l2cache);
	if (l2cache->fFatName)
		TString_Delete(l2cache->fFatName);
	if (l2cache->fDirName)
		TString_Delete(l2cache->fDirName);
	l2cache->fFatName = fat_name; 
	l2cache->fDirName = dir_name;
	l2cache->fDirNameLen = in_dir_len;
	THTTPL2Cache_Start(l2cache);
#endif /* SLIM_CONFIG_USE_L2CACHE */

	return SLIM_E_OK;
}

slim_pix
THTTPContentCache_KeepCacheEntry(THTTPContentCache *self, THTTPCacheKey *in_key)
{
	slim_int type;
	slim_pix pix;

	pix = THTTPContentCache_Find(self, slim_true, in_key, &type);
	if (pix == slim_pix_nil)
		return slim_pix_nil;

	/* use-count will be decremented in TidyHistoryBackForw */
	switch (type) {
	case SLIM_HTTP_CACHE_TYPE_MEMORY:
		THTTPContentCache_Use(self, pix, 1);
		break;
	default:
		if (!THTTPContentCache_Stick(self, in_key, 1, slim_true /* resolve redirect url */)) {
			return slim_pix_nil;
		}
		if (THTTPContentCache_Realize(self, in_key, &pix, slim_nil, slim_true /* resolve redirect url */)
			!= SLIM_E_OK) {
			return slim_pix_nil;
		}
		break;
	}
	return pix;
}

#endif /* SLIM_CONFIG_USE_HTTP */
