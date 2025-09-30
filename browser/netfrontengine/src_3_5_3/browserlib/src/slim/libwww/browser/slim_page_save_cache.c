/*
	slim_page_save_cache.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_PAGESAVE_CACHE

/* config */

#ifndef SLIM_CONFIG_PAGESAVECACHE_BUFFER_SIZE
#define SLIM_CONFIG_PAGESAVECACHE_BUFFER_SIZE 1024
#endif

static slim_pix TPageSaveCache_FindEntry(TPageSaveCache *self, TURLString in_url);
static void TPageSaveCache_RemoveEntry(TPageSaveCache *self, slim_pix in_entry_pix);

/* hash */
static slim_opaque
TPageSaveCacheEntry_GetHashKey(void *in_located_item)
{
	return (slim_opaque)((TPageSaveCacheEntry *)in_located_item)->fURL;
}

static slim_int
TPageSaveCacheEntry_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	TURLString url = (TURLString)in_item_key;
	SLIM_ASSERT(url);
	return (url) ? TURLString_Hash(url) : 0;
}

static slim_int
TPageSaveCacheEntry_ExtHash(slim_opaque in_ext_key)
{
	return TPageSaveCacheEntry_ItemHash(slim_nil, in_ext_key);
}

static slim_bool
TPageSaveCacheEntry_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, slim_int in_full_hash)
{
	return TURLString_EqualUS((TURLString)in_item_key, (TURLString)in_ext_key);
}

static void *
TPageSaveCacheEntry_HashLock(slim_opaque in_item_coll, slim_opaque in_item)
{
	return TTree_LocateItem((TTree*)in_item_coll, (slim_pix)in_item);
}

static void
TPageSaveCacheEntry_HashUnlock(slim_opaque in_item_coll, slim_opaque in_item)
{
	TTree_UnlocateItem((TTree*)in_item_coll, (slim_pix)in_item);
}

/* functions */

#define TPageSaveCache_TreeInitialize(self)					(TTree_Initialize(&(self)->fTree))
#define TPageSaveCache_TreeFinalize(self)					(TTree_Finalize(&(self)->fTree))
#define TPageSaveCache_Parent(self, pix)					(TTree_Parent(&(self)->fTree, pix))
#define TPageSaveCache_FirstChild(self, pix)				(TTree_FirstChild(&(self)->fTree, pix))
#define TPageSaveCache_LastChild(self, pix)					(TTree_LastChild(&(self)->fTree, pix))
#define TPageSaveCache_Prev(self, pix)						(TTree_Prev(&(self)->fTree, pix))
#define TPageSaveCache_Next(self, pix)						(TTree_Next(&(self)->fTree, pix))
#define TPageSaveCache_LockEntry(self, pix)					((TPageSaveCacheEntry *)TTree_LockItem(&(self)->fTree, pix))
#define TPageSaveCache_LockInfo(self, pix)					((TPageSaveCacheInfo *)TTree_LockItem(&(self)->fTree, pix))
#define TPageSaveCache_UnlockEntry(self, pix)				(TTree_UnlockItem(&(self)->fTree, pix))
#define TPageSaveCache_UnlockInfo(self, pix)				(TTree_UnlockItem(&(self)->fTree, pix))
#define TPageSaveCache_LocateEntry(self, pix)				((TPageSaveCacheEntry *)TTree_LocateItem(&(self)->fTree, pix))
#define TPageSaveCache_LocateInfo(self, pix)				((TPageSaveCacheInfo *)TTree_LocateItem(&(self)->fTree, pix))
#define TPageSaveCache_UnlocateEntry(self, pix)				(TTree_UnlocateItem(&(self)->fTree, pix))
#define TPageSaveCache_UnlocateInfo(self, pix)				(TTree_UnlocateItem(&(self)->fTree, pix))
#define TPageSaveCache_NewItem(self, size)					(TTree_NewItem(&(self)->fTree, size))
#define TPageSaveCache_Remove(self, pix)					(TTree_Remove(&(self)->fTree, pix))
#define TPageSaveCache_ChainChildAfter(self, p, a, pix)		(TTree_ChainChildAfter(&(self)->fTree, p, a, pix))
#define TPageSaveCache_ChainChildBefoer(self, p, b, pix)	(TTree_ChainChildBefore(&(self)->fTree, p, b, pix))
#define TPageSaveCache_ChainChildFirst(self, parent, pix)	(TTree_ChainChildFirst(&(self)->fTree, parent, pix))
#define TPageSaveCache_NewEntry(self)						(TTree_NewItem(&(self)->fTree, sizeof(TPageSaveCacheEntry)))
#define TPageSaveCache_NewInfo(self)						(TTree_NewItem(&(self)->fTree, sizeof(TPageSaveCacheInfo)))
#define TPageSaveCache_SetEntry(self, pix, entry)			(TTree_SetItem(&(self)->fTree, pix, entry, sizeof(TPageSaveCacheEntry)))
#define TPageSaveCache_SetInfo(self, pix, info)				(TTree_SetItem(&(self)->fTree, pix, info, sizeof(TPageSaveCacheInfo)))

enum {
	SLIM_PSCACHE_OBSOLETE_PREPARE,
	SLIM_PSCACHE_OBSOLETE_REMOVE,
	SLIM_PSCACHE_OBSOLETE_CANCEL,

	SLIM_PSCACHE_OBSOLETE_TYPES
};

static slim_bool
TPageSaveCache_CheckRedirection(TPageSaveCache *self, slim_pix in_info_pix, slim_bool *out_is_root)
{
	TPageSaveCacheInfo *info;
	slim_int flag;
	slim_pix info_pix, prev_info_pix, next_info_pix;
	slim_bool is_alias, is_root, has_redirection;

	SLIM_ENTER(TPageSaveCache_CheckRedirection);

	info = TPageSaveCache_LocateInfo(self, in_info_pix);
	is_alias = (info->fFlag & SLIM_PSCACHE_FLAG_ALIAS_REDIRECT);
	TPageSaveCache_UnlocateInfo(self, in_info_pix);

	/* search primary info */
	info_pix = in_info_pix;
	for (;;) {
		info = TPageSaveCache_LocateInfo(self, info_pix);
		prev_info_pix = info->fSameFilePrevInfoPix;
		flag = info->fFlag;
		TPageSaveCache_UnlocateInfo(self, info_pix);
		if (!(flag & (SLIM_PSCACHE_FLAG_ALIAS_REDIRECT|SLIM_PSCACHE_FLAG_ALIAS_ANON)))
			break;
		if (prev_info_pix == slim_pix_nil) {
			SLIM_ASSERT(slim_false);
			break;
		}
		info_pix = prev_info_pix;
	}
	is_root = (prev_info_pix == slim_pix_nil);	/* first info in the same file */

	if (out_is_root)
		*out_is_root = is_root;
	if (is_alias) {
		/*
			is_root != slim_false : alias URL of root      -> URL before redirection
			is_root == slim_false : alias URL of inclusion -> URL after  redirection
		*/
		return (is_root);
	}

	/* search redirect info */
	info = TPageSaveCache_LocateInfo(self, info_pix);
	next_info_pix = info->fSameFileNextInfoPix;
	TPageSaveCache_UnlocateInfo(self, info_pix);
	info_pix = next_info_pix;
	while (info_pix != slim_pix_nil) {
		info = TPageSaveCache_LocateInfo(self, info_pix);
		next_info_pix = info->fSameFileNextInfoPix;
		flag = info->fFlag;
		TPageSaveCache_UnlocateInfo(self, info_pix);
		if (!(flag & SLIM_PSCACHE_FLAG_ALIAS_ANON))
			break;
		info_pix = next_info_pix;
	}
	has_redirection = (flag & SLIM_PSCACHE_FLAG_ALIAS_REDIRECT);

	if (!has_redirection)
		return slim_false;

	/*
		is_root != slim_false : primary URL of root      -> URL after  redirection
		is_root == slim_false : primary URL of inclusion -> URL before redirection
	*/
	return (!is_root);
}

static slim_pix
TPageSaveCache_FindInfoPixByURL(TPageSaveCache *self, TURLString in_url, slim_bool in_resolve_redirect_url)
{
	slim_pix entry_pix, info_pix, cand_pix;
	TPageSaveCacheInfo *info;
	slim_time cand_time;

	SLIM_ENTER(TPageSaveCache_FindInfoPixByURL);

	SLIM_ASSERT(in_url);
	entry_pix = TPageSaveCache_FindEntry(self, in_url);
	if (entry_pix == slim_pix_nil)
		return slim_pix_nil;
	info_pix = TPageSaveCache_FirstChild(self, entry_pix);
	if (info_pix == slim_pix_nil) {
		SLIM_ASSERT(info_pix == slim_pix_nil);
		return slim_pix_nil;
	}

	/* search the latest candidate */
	cand_pix = info_pix;
	cand_time.day = cand_time.msec = 0;
	while (cand_pix != slim_pix_nil) {
		if (in_resolve_redirect_url || !TPageSaveCache_CheckRedirection(self, cand_pix, slim_nil)) {
			info = TPageSaveCache_LocateInfo(self, cand_pix);
			if (slim_time_cmp_greater_than(&info->fVisitTime, &cand_time)) {
				 cand_time = info->fVisitTime;
				 info_pix = cand_pix;
			}
			TPageSaveCache_UnlocateInfo(self, cand_pix);
		}
		cand_pix = TPageSaveCache_Next(self, cand_pix);
	}
	return info_pix;
}

static void
TPageSaveCache_GetCacheInfo(TPageSaveCache *self, slim_pix in_info_pix, TPageSaveCacheInfo *out_info)
{
	TPageSaveCacheInfo *info;

	SLIM_ENTER(TPageSaveCache_GetCacheInfo);
	
	TPageSaveCache_TidyInfo(self, out_info, slim_true);
	if (in_info_pix) {
		info = TPageSaveCache_LocateInfo(self, in_info_pix);
		out_info->fFlag = info->fFlag;
		out_info->fFileName = info->fFileName;
		out_info->fFileIdentifier = info->fFileIdentifier;
		out_info->fFormat = info->fFormat;
		out_info->fSameFilePrevInfoPix = info->fSameFilePrevInfoPix;
		out_info->fSameFileNextInfoPix = slim_pix_nil;
		out_info->fItemStart = info->fItemStart;
		out_info->fItemEnd = info->fItemEnd;
		out_info->fVisitTime = info->fVisitTime;
		out_info->fExpireTime = info->fExpireTime;
		out_info->fStatusCode = info->fStatusCode;
		out_info->fContentLength = info->fContentLength;
		out_info->fValidatorETag = info->fValidatorETag;
		out_info->fValidatorDate = info->fValidatorDate;
		TPageSaveCache_UnlocateInfo(self, in_info_pix);
	}
}

static slim_int
TPageSaveCacheInfo_GetOrMakeCoreSpecInfo(TPageSaveCacheInfo *self, slim_bool in_make,
										 TContentCoreSpecInfo *out_spec_info)
{
	TString str;

	SLIM_ENTER(TPageSaveCacheInfo_GetOrMakeCoreSpecInfo);

	if (!self)
		return SLIM_E_OK;

	slim_memset(out_spec_info, 0, sizeof(TContentCoreSpecInfo));
	if (self->fFlag & SLIM_PSCACHE_FLAG_PARTIAL)
		TContentCoreSpecInfo_SetPartial(out_spec_info, slim_true);
	if (self->fFlag & SLIM_PSCACHE_FLAG_VALIDATED)
		TContentCoreSpecInfo_SetValidatedPerSession(out_spec_info, slim_true);
	if (self->fFlag & SLIM_PSCACHE_FLAG_HISTORY_ONLY)
		TContentCoreSpecInfo_SetHistoryOnly(out_spec_info, slim_true);
	if (self->fFlag & SLIM_PSCACHE_FLAG_MEMORY_ONLY)
		TContentCoreSpecInfo_SetMemoryOnly(out_spec_info, slim_true);
	if (self->fFlag & SLIM_PSCACHE_FLAG_EXPIRES) {
		TContentCoreSpecInfo_SetExpireType(out_spec_info, SLIM_CONTENT_EXPIRE_VALID);
		TContentCoreSpecInfo_SetExpires(out_spec_info, &self->fExpireTime);
	}
	if (self->fFlag & SLIM_PSCACHE_FLAG_REVALIDATE)
		TContentCoreSpecInfo_SetExpireType(out_spec_info, SLIM_CONTENT_EXPIRE_MUST_REVALIDATE);
	TContentCoreSpecInfo_SetTime(out_spec_info, &self->fVisitTime);
	TContentCoreSpecInfo_SetContentLength(out_spec_info, self->fContentLength);
	TContentCoreSpecInfo_SetOriginLength(out_spec_info, -1);
	if (in_make) {
		/* deep copy */
		TContentCoreSpecInfo_SetValidatorETag(out_spec_info, slim_nil);
		TContentCoreSpecInfo_SetValidatorDate(out_spec_info, slim_nil);
		if (self->fValidatorETag) {
			str = String_NewTS(self->fValidatorETag);
			if (str == slim_nil)
				return SLIM_E_NOMEM;
			TContentCoreSpecInfo_SetValidatorETag(out_spec_info, str);
		}
		if (self->fValidatorDate) {
			str = String_NewTS(self->fValidatorDate);
			if (str == slim_nil)
				return SLIM_E_NOMEM;
			TContentCoreSpecInfo_SetValidatorDate(out_spec_info, str);
		}
	} else {
		/* shallow copy */
		TContentCoreSpecInfo_SetValidatorETag(out_spec_info, self->fValidatorETag);
		TContentCoreSpecInfo_SetValidatorDate(out_spec_info, self->fValidatorDate);
	}
	return SLIM_E_OK;
}

#define TPageSaveCacheInfo_GetCoreSpecInfo(self, info) (TPageSaveCacheInfo_GetOrMakeCoreSpecInfo((self),slim_false,(info)))
#define TPageSaveCacheInfo_MakeCoreSpecInfo(self, info) (TPageSaveCacheInfo_GetOrMakeCoreSpecInfo((self),slim_true,(info)))

static void
TPageSaveCache_SetValidatedPerSession(TPageSaveCache *self, slim_pix in_info_pix, slim_bool in_validated)
{
	TPageSaveCacheInfo *info;

	SLIM_ENTER(TPageSaveCache_SetValidatedPerSession);

	if (in_info_pix == slim_pix_nil)
		return;
	info = TPageSaveCache_LocateInfo(self, in_info_pix);
	if (in_validated)
		info->fFlag |= SLIM_PSCACHE_FLAG_VALIDATED;
	else
		info->fFlag &= ~SLIM_PSCACHE_FLAG_VALIDATED;
	TPageSaveCache_UnlocateInfo(self, in_info_pix);
}

static slim_bool
TPageSaveCache_CheckCollected(TPageSaveCache *self, slim_pix in_info_pix)
{
	TPageSaveCacheInfo *info;
	slim_bool collected;

	SLIM_ENTER(TPageSaveCache_CheckCollected);

	if (in_info_pix == slim_pix_nil)
		return slim_false;
	info = TPageSaveCache_LocateInfo(self, in_info_pix);
	collected = (info->fFlag & SLIM_PSCACHE_FLAG_COLLECTED);
	TPageSaveCache_UnlocateInfo(self, in_info_pix);
	return collected;
}

static void
TPageSaveCache_ClearCollected(TPageSaveCache *self)
{
	TPageSaveCacheInfo *info;
	slim_pix entry_pix, info_pix;
	
	entry_pix = TPageSaveCache_FirstChild(self, self->fRoot);
	while (entry_pix != slim_pix_nil) {
		info_pix = TPageSaveCache_FirstChild(self, entry_pix);
		while (info_pix != slim_pix_nil) {
			info = TPageSaveCache_LocateInfo(self, info_pix);
			info->fFlag &= ~SLIM_PSCACHE_FLAG_COLLECT_MASK;
			TPageSaveCache_UnlocateInfo(self, info_pix);
			info_pix = TPageSaveCache_Next(self, info_pix);
		}
		entry_pix = TPageSaveCache_Next(self, entry_pix);
	}
}

static void
TPageSaveCache_RemoveInfo(TPageSaveCache *self, slim_pix in_info_pix, slim_bool in_remove_entry)
{
	TPageSaveCacheInfo *info;
	slim_pix entry_pix;

	SLIM_ENTER(TPageSaveCache_RemoveInfo);

	SLIM_ASSERT(in_info_pix != slim_pix_nil);
	SLIM_ASSERT(TPageSaveCache_FirstChild(self, in_info_pix) == slim_pix_nil);

	entry_pix = TPageSaveCache_Parent(self, in_info_pix);
	info = TPageSaveCache_LocateInfo(self, in_info_pix);
	TPageSaveCache_TidyInfo(self, info, slim_false);
	TPageSaveCache_UnlocateInfo(self, in_info_pix);
	TPageSaveCache_Remove(self, in_info_pix);
	if (in_remove_entry && TPageSaveCache_FirstChild(self, entry_pix) == slim_pix_nil)
		TPageSaveCache_RemoveEntry(self, entry_pix);
}

static void
TPageSaveCache_RemoveEntry(TPageSaveCache *self, slim_pix in_entry_pix)
{
	TPageSaveCacheEntry *entry;
	slim_pix info_pix;

	SLIM_ENTER(TPageSaveCache_RemoveEntry);

	SLIM_ASSERT(in_entry_pix != slim_pix_nil);

	/* remove info */
	info_pix = TPageSaveCache_FirstChild(self, in_entry_pix);
	while (info_pix != slim_pix_nil) {
		TPageSaveCache_RemoveInfo(self, info_pix, slim_false);
		info_pix = TPageSaveCache_FirstChild(self, in_entry_pix);
	}

	THash_Remove1(&self->fHash, (slim_opaque)in_entry_pix);
	entry = TPageSaveCache_LocateEntry(self, in_entry_pix);
	TPageSaveCache_TidyEntry(self, entry, slim_false);
	TPageSaveCache_UnlocateEntry(self, in_entry_pix);
	TPageSaveCache_Remove(self, in_entry_pix);
}

static slim_pix
TPageSaveCache_AppendInfo(TPageSaveCache *self, slim_pix in_entry_pix, TPageSaveCacheInfo *in_info)
{
	slim_pix info_pix;
	TPageSaveCacheInfo *info, *prev_info;
	TFixedString filename = slim_nil;
	TString validator_etag = slim_nil;
	TString validator_date = slim_nil;

	SLIM_ENTER(TPageSaveCache_AppendInfo);

	SLIM_ASSERT(in_info && in_info->fFileName);
	if (in_info == slim_nil || in_info->fFileName == slim_nil)
		return slim_pix_nil;

	filename = FixedString_NewFS(in_info->fFileName);
	if (filename == slim_nil)
		goto memory_error;
	if (in_info->fValidatorETag) {
		validator_etag = String_NewTS(in_info->fValidatorETag);
		if (validator_etag == slim_nil)
			goto memory_error;
	}
	if (in_info->fValidatorDate) {
		validator_date = String_NewTS(in_info->fValidatorDate);
		if (validator_date == slim_nil)
			goto memory_error;
	}

	info_pix = TPageSaveCache_NewInfo(self);
	if (info_pix == slim_pix_nil)
		goto memory_error;

	SLIM_ASSERT(!(in_info->fFlag & SLIM_PSCACHE_FLAG_OBSOLETE));
	info = TPageSaveCache_LocateInfo(self, info_pix);
	TPageSaveCache_TidyInfo(self, info, slim_true);
	info->fFlag = in_info->fFlag;
	info->fFileName = filename;
	info->fFileIdentifier = in_info->fFileIdentifier;
	info->fFormat = in_info->fFormat;
	info->fSameFilePrevInfoPix = in_info->fSameFilePrevInfoPix;
	info->fSameFileNextInfoPix = slim_pix_nil;
	info->fItemStart = in_info->fItemStart;
	info->fItemEnd = in_info->fItemEnd;
	info->fVisitTime = in_info->fVisitTime;
	info->fExpireTime = in_info->fExpireTime;
	info->fStatusCode = in_info->fStatusCode;
	info->fContentLength = in_info->fContentLength;
	info->fValidatorETag = validator_etag;
	info->fValidatorDate = validator_date;
	if (in_info->fSameFilePrevInfoPix != slim_pix_nil) {
		prev_info = TPageSaveCache_LocateInfo(self, in_info->fSameFilePrevInfoPix);
		SLIM_ASSERT(prev_info->fSameFileNextInfoPix == slim_pix_nil);
		prev_info->fSameFileNextInfoPix = info_pix;
		TPageSaveCache_UnlocateInfo(self, in_info->fSameFilePrevInfoPix);
	}

	if (self->fMode & SLIM_PSCACHE_MODE_FLAG_FOR_COLLECTING)
		info->fFlag |= SLIM_PSCACHE_FLAG_COLLECTED;

	TPageSaveCache_UnlocateEntry(self, info_pix);
	TPageSaveCache_ChainChildFirst(self, in_entry_pix, info_pix);

	return info_pix;

memory_error:
	if (filename)
		TFixedString_Delete(filename);
	if (validator_etag)
		TString_Delete(validator_etag);
	if (validator_date)
		TString_Delete(validator_date);
	return slim_pix_nil;
}

static slim_pix
TPageSaveCache_AppendEntry(TPageSaveCache *self, TURLString in_url)
{
	slim_pix entry_pix;
	TPageSaveCacheEntry *entry;
	slim_int hash_val;
	TURLString url = slim_nil;

	SLIM_ENTER(TPageSaveCache_AppendEntry);

	SLIM_ASSERT(in_url != slim_nil);
	if (in_url == slim_nil)
		return slim_pix_nil;

	/* SLIM_FROM_PUSH(SLIM_CHANNEL_FROM_PAGESAVE_CACHE); */
	url = URLString_NewUS(in_url);
	/* SLIM_FROM_POP(); */
	if (url == slim_nil)
		return slim_pix_nil;

	entry_pix = TPageSaveCache_NewEntry(self);
	if (entry_pix == slim_pix_nil) {
		TURLString_Delete(url);
		return slim_pix_nil;
	}

	entry = TPageSaveCache_LocateEntry(self, entry_pix);
	TPageSaveCache_TidyEntry(self, entry, slim_true);
	entry->fURL = url;
	if (!THash_Find1(&self->fHash, (slim_opaque)in_url, &hash_val))
		THash_Insert1(&self->fHash, (slim_opaque)entry_pix, entry, hash_val);
	else
		SLIM_ASSERT(slim_false);
	TPageSaveCache_UnlocateEntry(self, entry_pix);
	TPageSaveCache_ChainChildFirst(self, self->fRoot, entry_pix);

	return entry_pix;
}

static slim_pix
TPageSaveCache_FindEntry(TPageSaveCache *self, TURLString in_url)
{
	SLIM_ENTER(TPageSaveCache_FindEntry);
	return (slim_pix)THash_Find1(&self->fHash, (slim_opaque)in_url, slim_nil);
}

slim_pix
TPageSaveCache_FindInfoByInfo(TPageSaveCache *self, slim_pix in_entry_pix, TPageSaveCacheInfo *in_info)
{
	slim_pix info_pix;
	TPageSaveCacheInfo *info;
	slim_bool found = slim_false;

	SLIM_ENTER(TPageSaveCache_FindInfoByInfo);

	SLIM_ASSERT(in_entry_pix != slim_pix_nil);
	SLIM_ASSERT(in_info->fFileName);

	info_pix = TPageSaveCache_FirstChild(self, in_entry_pix);
	while (info_pix != slim_pix_nil) {
		info = TPageSaveCache_LocateInfo(self, info_pix);
		if (TFixedString_EqualFS(in_info->fFileName, info->fFileName) &&
			in_info->fFileIdentifier == info->fFileIdentifier &&
			in_info->fFormat == info->fFormat &&
			in_info->fItemStart == info->fItemStart &&
			in_info->fItemEnd == info->fItemEnd)
			found = slim_true;
		TPageSaveCache_UnlocateInfo(self, info_pix);
		if (found)
			break;
		info_pix = TPageSaveCache_Next(self, info_pix);
	}
	return info_pix;
}

static slim_pix
TPageSaveCache_FindInfoByFileName(TPageSaveCache *self, slim_pix in_entry_pix, TFixedString in_filename, slim_pix in_prev_info_pix)
{
	slim_pix info_pix;
	TPageSaveCacheInfo *info;
	slim_bool found = slim_false;

	SLIM_ENTER(TPageSaveCache_FindInfoByFileName);

	SLIM_ASSERT(in_entry_pix != slim_pix_nil);
	SLIM_ASSERT(in_filename);

	if (in_prev_info_pix == slim_pix_nil)
		info_pix = TPageSaveCache_FirstChild(self, in_entry_pix);
	else
		info_pix = TPageSaveCache_Next(self, in_prev_info_pix);
	while (info_pix != slim_pix_nil) {
		info = TPageSaveCache_LocateInfo(self, info_pix);
		if (TFixedString_EqualFS(in_filename, info->fFileName))
			found = slim_true;
		TPageSaveCache_UnlocateInfo(self, info_pix);
		if (found)
			break;
		info_pix = TPageSaveCache_Next(self, info_pix);
	}
	return info_pix;
}

static slim_pix
TPageSaveCache_FindInfoByPix(TPageSaveCache *self, slim_pix in_prev_info_pix)
{
	slim_pix entry_pix, info_pix;
	TPageSaveCacheInfo *info;
	slim_bool found = slim_false;

	SLIM_ENTER(TPageSaveCache_FindInfoByPix);

	if (in_prev_info_pix == slim_pix_nil) {
		entry_pix = TPageSaveCache_FirstChild(self, self->fRoot);
		if (entry_pix == slim_pix_nil)
			return slim_pix_nil;
		info_pix = TPageSaveCache_FirstChild(self, entry_pix);
		SLIM_ASSERT(info_pix != slim_pix_nil);
	} else {
		entry_pix = TPageSaveCache_Parent(self, in_prev_info_pix);
		info_pix = TPageSaveCache_Next(self, in_prev_info_pix);
		if (info_pix == slim_pix_nil) {
			entry_pix = TPageSaveCache_Next(self, entry_pix);
			if (entry_pix == slim_pix_nil)
				return slim_pix_nil;
			info_pix = TPageSaveCache_FirstChild(self, entry_pix);
			SLIM_ASSERT(info_pix != slim_pix_nil);
		}
	}

	for (;;) {
		info = TPageSaveCache_LocateInfo(self, info_pix);
		if (info->fSameFilePrevInfoPix == slim_pix_nil &&
			!(info->fFlag & SLIM_PSCACHE_FLAG_OBSOLETE))
			found = slim_true;
		TPageSaveCache_UnlocateInfo(self, info_pix);
		if (found)
			return info_pix;
		info_pix = TPageSaveCache_Next(self, info_pix);
		if (info_pix == slim_pix_nil) {
			entry_pix = TPageSaveCache_Next(self, entry_pix);
			if (entry_pix == slim_pix_nil)
				return slim_pix_nil;
			info_pix = TPageSaveCache_FirstChild(self, entry_pix);
			SLIM_ASSERT(info_pix != slim_pix_nil);
		}
	}
}

static slim_int
PageSaveCache_ReadContentSpec_ReadAndDeserialize(slim_int in_src_fd, slim_byte *in_buffer,
												 slim_int in_buffer_size, slim_int in_remain,
												 TPageSaveCacheInfo *in_psc_info, TBrowserPageSaveInfo *in_psv_info)
{
	slim_int all_deserialize_len;
	slim_int deserialize_remain;
	slim_int deserialize_result;
	slim_int deserialize_start;
	slim_int read_remain;
	slim_int read_start;

	SLIM_ASSERT(in_remain > 0);
	SLIM_ASSERT(in_buffer);
	SLIM_ASSERT(in_buffer_size > 0);

	/*
      +--------------------------------------------------------------------+
      |  in_buffer                                                         |
      +--------------------------------------------------------------------+
      <-deserialized--><----------------------------><--------------------->
                       A     deserialize_remain      A     read_remain
                       |                             |
                deserialize_start                read_start
	 */

	all_deserialize_len = 0;
	deserialize_start = 0;
	deserialize_remain = 0;

	while (all_deserialize_len < in_remain) {
		read_start = deserialize_start + deserialize_remain;
		read_remain = in_buffer_size - read_start;
		if (read_remain > 0) {
			slim_int data_read_len;
			SLIM_ASSERT(read_remain <= in_buffer_size);
			SLIM_LOG_FUNCENTER(File, Read, in_src_fd, ("size=%d (TPageSaveCache ReadContentSpec)", read_remain));
			data_read_len = slimFileReadPeer(in_src_fd, in_buffer + read_start, read_remain);
			SLIM_LOG_FUNCEXIT(("ret=%d", data_read_len));
			if (data_read_len < 0) {
				return SLIM_E_GENERIC;
			}
			deserialize_remain += data_read_len;
		}

		deserialize_result = TBrowserPageSaveInfo_Deserialize(in_psv_info, in_psc_info->fFormat,
															  in_buffer + deserialize_start, deserialize_remain);
		/* (deserialize_result <= 0) ? "error code SLIM_E_*" : "deserialize length" */

		if (deserialize_result <= 0) {
			switch (deserialize_result) {
			case SLIM_E_WOULDBLOCK:
				if (deserialize_remain != 0) {
					slim_memmove(in_buffer, in_buffer + deserialize_start, deserialize_remain);
				}
				deserialize_start = 0;
				break;
			case SLIM_E_OK:
				return SLIM_E_OK; /* success */
			default:
				return deserialize_result; /* error */
			}
		} else {
			/* now deserialize_result is meaning "deserialize length" */
			deserialize_start += deserialize_result;
			deserialize_remain -= deserialize_result;
			all_deserialize_len += deserialize_result;

			if (deserialize_remain == 0) {
				deserialize_start = 0;
			}
		}
	}

	SLIM_ASSERT(in_remain == all_deserialize_len);
	return SLIM_E_OK;
}

static slim_int
TPageSaveCache_ReadContentSpec(TPageSaveCache *self, TContentClass *in_cont_class,
							   TURLString in_url, slim_int in_method, TPostData in_post_data,
							   TContentSpec in_spec, slim_bool in_resolve_redirect_url)
{
	TBrowserPageSaveInfo *psv_info;
	TBrowserPageSaveItem *psv_item;
	TPageSaveCacheInfo psc_info;
	TContentCoreSpecInfo spec_info;
	TURLString primary_url;
	slim_int id, fd, i, err, type;
	slim_byte *buf;
	slim_pix info_pix;
	slim_bool match, resolve, is_root, id_is_ok;
	slim_int deserialize_result;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	is_root = slim_false;
#endif

	SLIM_BOOL_UNINITIALIZE(is_root);

	SLIM_ENTER(TPageSaveCache_ReadContentSpec);

search:
	info_pix = TPageSaveCache_FindInfoByURL(self, in_url, in_resolve_redirect_url, &psc_info);
	if (info_pix == slim_pix_nil)
		return SLIM_E_NOTFOUND;
	psv_info = &self->fPageSaveInfo;
	SLIM_LOG_FUNCENTER(File, Open, 0, ("readopen (TPageSaveCache ReadContentSpec)"));
	fd = slimFileOpenPeer(TFixedString_Lock(psc_info.fFileName), SLIM_STREAM_READ);
	SLIM_LOG_FUNCEXIT(("ret=%d", fd));
	TFixedString_Unlock(psc_info.fFileName);
	if (fd == -1) {
		/* file open error */
		TPageSaveCache_RemoveAllInfoByFileName(self, psc_info.fFileName);
		TPageSaveCache_TidyInfo(self, &psc_info, slim_true);
		goto search;
	}

	buf = slim_memory_alloc(SLIM_CONFIG_PAGESAVECACHE_BUFFER_SIZE);
	if (!buf) {
		SLIM_LOG_FUNCENTER(File, Close, fd, ("(TPageSaveCache ReadContentSpec)"));
		slimFileClosePeer(fd);
		SLIM_LOG_FUNCEXIT((""));
		TPageSaveCache_TidyInfo(self, &psc_info, slim_true);
		return SLIM_E_NOMEM;
	}

	if (self->fGetFileIdentifierProc) {
		id = (*self->fGetFileIdentifierProc)(psc_info.fFileName);
		if (id == psc_info.fFileIdentifier) {
			id_is_ok = slim_true;
		} else {
			/* file is modified, re-analyze */
			TPageSaveCache_RemoveAllInfoByFileName(self, psc_info.fFileName);
			id_is_ok = slim_false;
			psc_info.fItemStart = 0;
			psc_info.fItemEnd = SLIM_INT_MAX;	/* Ugh!: */
		}
	} else {
		id_is_ok = slim_true;
	}

	TBrowserPageSaveInfo_InitializeX(psv_info, self->fPageSaveInfoClass);
	if (!id_is_ok) {
		SLIM_ASSERT(TBrowserPageSaveInfo_NotificationReceiver(psv_info) == slim_nil);
		SLIM_ASSERT(!psv_info->fFileName);
		TBrowserPageSaveInfo_SetNotificationReceiver(psv_info, (slim_opaque)self);
		psv_info->fFileName = psc_info.fFileName;	/* shallow copy */
	}
	TBrowserPageSaveInfo_PrepareDeserialize(psv_info, psc_info.fItemStart, psc_info.fFormat);
	if (psc_info.fItemStart > 0) {
		SLIM_LOG_FUNCENTER(File, Seek, fd, ("(TPageSaveCache ReadContentSpec)"));
		slimFileSeekPeer(fd, psc_info.fItemStart, SLIM_SEEK_SET);
		SLIM_LOG_FUNCEXIT((""));
	}

	deserialize_result = PageSaveCache_ReadContentSpec_ReadAndDeserialize(fd, buf, SLIM_CONFIG_PAGESAVECACHE_BUFFER_SIZE,
																		  psc_info.fItemEnd - psc_info.fItemStart,
																		  &psc_info, psv_info);

	slim_memory_free(buf);
	SLIM_LOG_FUNCENTER(File, Close, fd, ("(TPageSaveCache ReadContentSpec)"));
	slimFileClosePeer(fd);
	SLIM_LOG_FUNCEXIT((""));
	if (!id_is_ok) {
		psv_info->fFileName = slim_nil;
		TBrowserPageSaveInfo_SetNotificationReceiver(psv_info, slim_nil);
		SLIM_ASSERT(self->fGetFileIdentifierProc);
		id = (*self->fGetFileIdentifierProc)(psc_info.fFileName);
		TPageSaveCache_SetFileIdentifier(self, psc_info.fFileName, id);
		TPageSaveCache_TidyInfo(self, &psc_info, slim_true);
		TBrowserPageSaveInfo_Finalize(psv_info);
		goto search;		
	}
	if (deserialize_result != SLIM_E_OK) {
		TPageSaveCache_TidyInfo(self, &psc_info, slim_true);
		TBrowserPageSaveInfo_Finalize(psv_info);
		return deserialize_result;
	}

	SLIM_ASSERT(TContentSpec_URL(in_spec) != slim_nil);
	if (psc_info.fItemEnd < SLIM_INT_MAX)
		TPageSaveCache_CheckRedirection(self, info_pix, &is_root);
	type = SLIM_ALIAS_URL_TYPE_ALL;
	primary_url = TAliasURLDict_ConvURLAliasToPrimary(&psv_info->fAliasURLDict, in_url, &type);
	for (i = 0; i < psv_info->fItems; i++) {
		resolve = slim_false;
		psv_item = &psv_info->fItem[i];
		if (psc_info.fItemEnd == SLIM_INT_MAX) {
			is_root = (i == 0);
		}
		if (is_root) {
			match = TURLString_EqualUS(psv_item->fURL, in_url);
			if (primary_url != slim_nil) {
				if (!match && (type == SLIM_ALIAS_URL_TYPE_ANON || in_resolve_redirect_url)) {
					if (TURLString_EqualUS(psv_item->fURL, primary_url)) {
						match = slim_true;
						if (type == SLIM_ALIAS_URL_TYPE_REDIRECT && in_resolve_redirect_url)
							resolve = slim_true;
					}
				}
			}
		} else {
			match = TURLString_EqualUS(psv_item->fURL, (primary_url == slim_nil) ? in_url : primary_url);
			if (primary_url != slim_nil) {
				if (match && type == SLIM_ALIAS_URL_TYPE_REDIRECT && in_resolve_redirect_url)
					resolve = slim_true;
				if (!match && (type == SLIM_ALIAS_URL_TYPE_ANON || in_resolve_redirect_url)) {
					if (TURLString_EqualUS(psv_item->fURL, in_url))
						match = slim_true;
				}
			}
		}
		if (match) {
			if (resolve)
				TContentSpec_SetURLByRedirect(in_spec, URLString_NewUS(primary_url));
			err = TBrowserPageSaveItem_SetContentSpec(psv_item, in_cont_class, in_spec);
			if (err == SLIM_E_OK) {
				/* set validators */
				TContentCoreSpecInfo_Initialize(&spec_info);
				err = TPageSaveCacheInfo_MakeCoreSpecInfo(&psc_info, &spec_info);
				if (err == SLIM_E_OK)
					TContentSpec_RobContentCoreSpecInfo(in_spec, &spec_info);
				TContentCoreSpecInfo_Finalize(&spec_info);
			}
			TPageSaveCache_TidyInfo(self, &psc_info, slim_true);	/* Do not free */
			TBrowserPageSaveInfo_Finalize(psv_info);
			return err;
		}
	}

	SLIM_ASSERT(slim_false);
	TPageSaveCache_TidyInfo(self, &psc_info, slim_true);
	TBrowserPageSaveInfo_Finalize(psv_info);
	return SLIM_E_NOTFOUND;
}

#if 0
/* need from TPageSaveCache_DefaultPrepareContentSpec() */
static slim_int
TPageSaveCache_NewContentSpec(TPageSaveCache *self, TContentClass *in_cont_class,
							  TURLString in_url, slim_int in_method, TPostData in_post_data,
							  slim_bool in_resolve_redirect_url, TContentSpec *out_spec)
{
	slim_int err;
	TContentSpec spec;

	SLIM_ENTER(TPageSaveCache_NewContentSpec);

	SLIM_ASSERT(out_spec != slim_nil);

	*out_spec = slim_nil;
	spec = Content_NewContentSpec(in_cont_class, slim_nil);
	if (spec == slim_nil)
		return SLIM_E_NOMEM;

	err = TPageSaveCache_ReadContentSpec(self, in_cont_class,
		in_url, in_method, in_post_data, spec, in_resolve_redirect_url);
	if (err == SLIM_E_OK)
		*out_spec = spec;
	else
		TContentSpec_Disuse(spec);

	return err;
}
#endif

static slim_int
TPageSaveCache_DefaultPrepareContentSpec(TPageSaveCache *self, TContentRequest *in_req, TContentSpec *out_spec)
{
#if 0
	TContentChannelClass *channel_class;
	slim_int cache, by, flag, retriever, type;

	SLIM_ENTER(TPageSaveCache_DefaultPrepareContentSpec);

	channel_class = Content_ChannelClass(in_req->fClass,
		TContentRequest_URL(in_req), TContentRequest_SchemeID(in_req));
	cache = TContentRequest_CacheMode(in_req);
	by = TContentRequest_By(in_req);
	if (cache == SLIM_CONTENT_CACHE_USEDEFAULT)
		cache = in_req->fClass->fDefaultCacheMode;
	if (in_req->fClass->fDefaultCacheMode == SLIM_CONTENT_CACHE_CACHEONLY)
		cache = SLIM_CONTENT_CACHE_CACHEONLY;
	if (TContentRequest_SchemeID(in_req) != SLIM_URL_SCHEME_HTTP &&
		TContentRequest_SchemeID(in_req) != SLIM_URL_SCHEME_HTTPS)
		return SLIM_E_NOTFOUND;
	flag = SLIM_FLAG_NONE;
	if (cache == SLIM_CONTENT_CACHE_CACHEONLY)
		flag |= SLIM_RETRIEVER_FLAG_RESOLVE_REDIRECT_URL;
	if (by & SLIM_CONTENT_BY_HISTORY)
		flag |= (SLIM_RETRIEVER_FLAG_BY_HISTORY | SLIM_RETRIEVER_FLAG_RESOLVE_REDIRECT_URL);
	retriever = (*channel_class->fDetermineRetrieverProc)(channel_class,
		in_req->fURL, in_req->fMethod, in_req->fPostData, cache, flag, &type);
	if (retriever == SLIM_CONTENT_RETRIEVER_CACHE)
		return SLIM_E_NOTFOUND;	/* use HTTP cache */

	return TPageSaveCache_NewContentSpec(self, in_req->fClass, TContentRequest_URL(in_req),
		TContentRequest_Method(in_req), TContentRequest_PostData(in_req),
		(flag & SLIM_RETRIEVER_FLAG_RESOLVE_REDIRECT_URL), out_spec);
#else

	SLIM_ENTER(TPageSaveCache_DefaultPrepareContentSpec);

	return SLIM_E_NOTFOUND;	/* now always use channel (temporally) */
#endif
}

slim_int
PageSaveCache_PrepareContentSpec(TContentSpecFactory *in_factory, TContentRequest *in_req, TContentSpec *out_spec)
{
	TContentClass *contcls = in_factory->fContentClass;
	TPageSaveCache *self = (TPageSaveCache *)in_factory->fUserData;
	slim_int err, cachemode, cont_spc_list_flag;
	slim_bool can_share;

	SLIM_ENTER(TPageSaveCache_PrepareContentSpec);

	if (self->fMode == SLIM_PSCACHE_MODE_DISABLE)
		return Content_DefaultPrepareContentSpec(contcls, in_req, out_spec);

	*out_spec = Content_FindContentSpec(contcls, in_req, &can_share, &cachemode);
	if (*out_spec && can_share)
		return Content_DefaultPrepareContentSpec(contcls, in_req, out_spec);

	TContentRequest_SetCacheMode(in_req, cachemode);

	err = TPageSaveCache_DefaultPrepareContentSpec(self, in_req, out_spec);

	if (err == SLIM_E_OK) {
		cont_spc_list_flag = TContentRequest_IsShareInhibited(in_req) ? SLIM_CONTSPCLIST_FLAG_INHIBIT_SHARE : SLIM_FLAG_NONE;
		cont_spc_list_flag |= SLIM_CONTSPCLIST_FLAG_INACTIVE;
		if (TContentSpecList_Append(&contcls->fContentSpecList, *out_spec, cont_spc_list_flag)) {
			TContentSpec_SetCacheType(*out_spec, SLIM_CONTENT_CACHE_TYPE_PAGESAVECACHE);
		} else {
			TContentSpec_Disuse(*out_spec);
			err = SLIM_E_NOMEM;
		}
	}
	if (err == SLIM_E_NOTFOUND)
		return Content_PrepareContentSpecWithChannel(contcls, in_req, out_spec);
	return err;
}

static slim_int
PageSaveCache_InclusionFlag(TBrowserPageSaveItem *in_item)
{
	slim_int flag;

	flag = SLIM_FLAG_NONE;

	if (in_item->fInclusionInfo & SLIM_PAGESAVE_REQ_IMAGE)
		flag |= SLIM_PSCACHE_FLAG_IMAGE_REQUESTED;
	if (in_item->fInclusionInfo & SLIM_PAGESAVE_REQ_EXT_CSS)
		flag |= SLIM_PSCACHE_FLAG_EXTCSS_REQUESTED;
	if (in_item->fInclusionInfo & SLIM_PAGESAVE_REQ_EXT_SCRIPT)
		flag |= SLIM_PSCACHE_FLAG_EXTSCRIPT_REQUESTED;
	if (in_item->fInclusionInfo & SLIM_PAGESAVE_REQ_NSP_STREAM)
		flag |= SLIM_PSCACHE_FLAG_NSPSTREAM_REQUESTED;

	if (in_item->fInclusionInfo & SLIM_PAGESAVE_CTSHAS_IMAGE) {
		if (!(in_item->fInclusionInfo & SLIM_PAGESAVE_REQ_IMAGE) ||
			!(in_item->fInclusionInfo & SLIM_PAGESAVE_SAVE_IMAGE))
			flag |= SLIM_PSCACHE_FLAG_IMAGE_LACKED;
	}
	if (in_item->fInclusionInfo & SLIM_PAGESAVE_CTSHAS_EXT_CSS) {
		if (!(in_item->fInclusionInfo & SLIM_PAGESAVE_REQ_EXT_CSS) ||
			!(in_item->fInclusionInfo & SLIM_PAGESAVE_SAVE_EXT_CSS))
			flag |= SLIM_PSCACHE_FLAG_EXTCSS_LACKED;
	}
	if (in_item->fInclusionInfo & SLIM_PAGESAVE_CTSHAS_EXT_SCRIPT) {
		if (!(in_item->fInclusionInfo & SLIM_PAGESAVE_REQ_EXT_SCRIPT) ||
			!(in_item->fInclusionInfo & SLIM_PAGESAVE_SAVE_EXT_SCRIPT))
			flag |= SLIM_PSCACHE_FLAG_EXTSCRIPT_LACKED;
	}
	if (in_item->fInclusionInfo & SLIM_PAGESAVE_CTSHAS_NSP_STREAM) {
		if (!(in_item->fInclusionInfo & SLIM_PAGESAVE_REQ_NSP_STREAM) ||
			!(in_item->fInclusionInfo & SLIM_PAGESAVE_SAVE_NSP_STREAM))
			flag |= SLIM_PSCACHE_FLAG_NSPSTREAM_LACKED;
	}

	return flag;
}

static slim_bool
PageSaveCache_NotifyFileName(TBrowserPageSaveInfo *self, TFixedString in_old_name, TFixedString in_new_name)
{
	TPageSaveCache *psv_cache;

	SLIM_ENTER(PageSaveCache_NotifyFileName);

	psv_cache = (TPageSaveCache *)self->fNotificationReceiver;

	psv_cache->fPrevItemPix = slim_pix_nil;
	if (in_old_name)
		TPageSaveCache_RemoveObsoleteInfo(psv_cache, in_old_name, SLIM_PSCACHE_OBSOLETE_REMOVE);
	if (in_new_name)
		TPageSaveCache_RemoveObsoleteInfo(psv_cache, in_new_name, SLIM_PSCACHE_OBSOLETE_PREPARE);

	return slim_true;
}

static slim_int
PageSaveCache_NotifyPageSaveItem(TBrowserPageSaveInfo *in_info, TBrowserPageSaveItem *in_item)
{
	TPageSaveCache *psv_cache;
	TPageSaveCacheInfo psc_info;
	TPageSaveItemPosInfo *pos_info;
	TContentCoreSpecInfo spec_info;
	slim_int def_expire, err = SLIM_E_OK;
	slim_pix pix;

	SLIM_ENTER(PageSaveCache_NotifyPageSaveItem);

	pos_info = &in_info->fCtx.fItemPosInfo;

	psv_cache = (TPageSaveCache *)in_info->fNotificationReceiver;
	if (!psv_cache)
		return SLIM_E_OK;

	if (in_item == slim_nil) {
		/* all items are registered */
		psv_cache->fPrevItemPix = slim_pix_nil;
		return SLIM_E_OK;
	}

	if (in_item->fURL == slim_nil || in_info->fFileName == slim_nil)
		return SLIM_E_OK;

	TPageSaveCache_TidyInfo(psv_cache, &psc_info, slim_true);
	psc_info.fFlag = PageSaveCache_InclusionFlag(in_item);
	psc_info.fFileName = in_info->fFileName;	/* just reference */
	psc_info.fFileIdentifier = 0;
	psc_info.fFormat = in_info->fCtx.fFormat;
	psc_info.fSameFilePrevInfoPix = psv_cache->fPrevItemPix;
	psc_info.fSameFileNextInfoPix = slim_pix_nil;
	psc_info.fItemStart = TPageSaveItemPosInfo_StartPos(pos_info);
	psc_info.fItemEnd = TPageSaveItemPosInfo_EndPos(pos_info);

	psc_info.fVisitTime.day = in_item->fTime.day;
	psc_info.fVisitTime.msec = in_item->fTime.msec;
	psc_info.fContentLength = in_item->fContentLength;
	if (in_item->fCoreSpecFlag & SLIM_CORESPEC_FLAG_PARTIAL)
		psc_info.fFlag |= SLIM_PSCACHE_FLAG_PARTIAL;
	if (in_item->fCoreSpecFlag & SLIM_CORESPEC_FLAG_HISTORY_ONLY)
		psc_info.fFlag |= SLIM_PSCACHE_FLAG_HISTORY_ONLY;
	if (in_item->fCoreSpecFlag & SLIM_CORESPEC_FLAG_MEMORY_ONLY)
		psc_info.fFlag |= SLIM_PSCACHE_FLAG_MEMORY_ONLY;
	switch (in_item->fExpireType) {
	case SLIM_CONTENT_EXPIRE_VALID:
		psc_info.fFlag |= SLIM_PSCACHE_FLAG_EXPIRES;
		psc_info.fExpireTime = in_item->fExpires;
		break;
	case SLIM_CONTENT_EXPIRE_MUST_REVALIDATE:
		psc_info.fFlag |= SLIM_PSCACHE_FLAG_REVALIDATE;
		break;
	case SLIM_CONTENT_EXPIRE_NONE:
	default:
		break;
	}

	psc_info.fStatusCode = slim_inet_read_http_status_line(in_item->fHeader, slim_nil, slim_nil, slim_nil, slim_nil);

	if (psv_cache->fHTTPChannelClass)
		def_expire = psv_cache->fHTTPChannelClass->fDefaultCacheExpirePeriod;
	else
		def_expire = -1;	/* Ugh!: */
	TContentCoreSpecInfo_Initialize(&spec_info);
	err = TContentCoreSpecInfo_ReadHTTPHeader(&spec_info, in_item->fHeader, &psc_info.fVisitTime, def_expire,
		psv_cache->fContentClass->fFlag);
	if (err == SLIM_E_OK) {
		psc_info.fValidatorETag = TContentCoreSpecInfo_ValidatorETag(&spec_info);	/* just reference */
		psc_info.fValidatorDate = TContentCoreSpecInfo_ValidatorDate(&spec_info);	/* just reference */

		pix = TPageSaveCache_UpdateInfo(psv_cache, in_item->fURL, &psc_info,
										(in_item->fTime.day != 0 || in_item->fTime.msec != 0));
		if (pix != slim_pix_nil)
			psv_cache->fPrevItemPix = pix;
	} else {
		pix = slim_pix_nil;
	}
	TContentCoreSpecInfo_Finalize(&spec_info);

	if (pix == slim_pix_nil)
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

static slim_int
PageSaveCache_NotifyAliasURL(TBrowserPageSaveInfo *in_info, TURLString in_url, TURLString in_alias_url,
							 slim_int in_alias_type)
{
	TPageSaveCache *psv_cache;
	TPageSaveCacheInfo *psc_info, new_psc_info;
	TPageSaveCacheEntry *psc_entry;
	TURLString url;
	slim_pix info_pix, prev_info_pix, new_info_pix, entry_pix;

	SLIM_ENTER(PageSaveCache_NotifyAliasURL);

	psv_cache = (TPageSaveCache *)in_info->fNotificationReceiver;
	if (!psv_cache)
		return SLIM_E_OK;

	if (in_url == slim_nil || in_alias_url == slim_nil
		|| TURLString_EqualUS(in_url, in_alias_url)) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_OK;
	}

	info_pix = psv_cache->fPrevItemPix;
	while (info_pix != slim_pix_nil) {
		entry_pix = TPageSaveCache_Parent(psv_cache, info_pix);
		psc_entry = TPageSaveCache_LocateEntry(psv_cache, entry_pix);
		url = psc_entry->fURL;
		TPageSaveCache_UnlocateEntry(psv_cache, entry_pix);
		if (TURLString_EqualUS(url, in_url)) {
			TPageSaveCache_GetCacheInfo(psv_cache, info_pix, &new_psc_info);
			new_psc_info.fSameFilePrevInfoPix = psv_cache->fPrevItemPix;
			new_psc_info.fSameFileNextInfoPix = slim_pix_nil;
			switch (in_alias_type) {
			case SLIM_ALIAS_URL_TYPE_REDIRECT:
				new_psc_info.fFlag |= SLIM_PSCACHE_FLAG_ALIAS_REDIRECT;
				break;
			case SLIM_ALIAS_URL_TYPE_ANON:
			default:
				new_psc_info.fFlag |= SLIM_PSCACHE_FLAG_ALIAS_ANON;
				break;
			}
			new_info_pix = TPageSaveCache_UpdateInfo(psv_cache, in_alias_url, &new_psc_info, slim_true);
			if (new_info_pix == slim_pix_nil)
				return SLIM_E_NOMEM;
			psv_cache->fPrevItemPix = new_info_pix;
			return SLIM_E_OK;
		} else {
			/* skip other alias urls */
			psc_info = TPageSaveCache_LocateInfo(psv_cache, info_pix);
			prev_info_pix = psc_info->fSameFilePrevInfoPix;
			TPageSaveCache_UnlocateInfo(psv_cache, info_pix);
		}
		info_pix = prev_info_pix;
	}
	SLIM_ASSERT(slim_false);
	return SLIM_E_OK;
}

slim_bool
TBrowserPageSaveInfo_PrepareDeserialize(TBrowserPageSaveInfo *self, slim_int in_start_pos, slim_int in_format)
{
	SLIM_ENTER(TBrowserPageSaveInfo_PrepareDeserialize);

	self->fCtx.fCurPos = in_start_pos;
	if (in_start_pos == 0)
		return slim_true;
	self->fItems = 1;

	switch (in_format & SLIM_PAGESAVE_TYPE_MASK) {
#ifdef SLIM_CONFIG_USE_PAGESAVE_SLIM
	case SLIM_PAGESAVE_TYPE_SLIM:
		if (!TBrowserPageSaveInfo_InitForDeserialize(self))
			return slim_false;
		break;
#endif
#ifdef SLIM_CONFIG_USE_PAGESAVE_MHT
	case SLIM_PAGESAVE_TYPE_MHT:
		self->fCtx.fCurState = SLIM_PAGESAVE_STATE_START;
		break;
#endif
	default:
		return slim_false;
	}
	return slim_true;
}

/* callback functions */

static TPageSaveCache *
PageSaveCache_GetSelfFromHTTPChannelClass(THTTPChannelClass *in_class)
{
	TContentClass *cont_class;
	TContentSpecFactory *factory;
	TPageSaveCache *self = slim_nil;

	SLIM_ENTER(PageSaveCache_GetSelfFromHTTPChannelClass);

	cont_class = in_class->fContentClass;
	if (cont_class) {
		factory = cont_class->fContentSpecFactory;
		if (factory)
			self = (TPageSaveCache *)factory->fUserData;
	}
	return self;
}

static slim_int
PageSaveCache_DetermineRetriever(TContentChannelClass *in_class,
								 TURLString in_url, slim_int in_method, TPostData in_post_data,
								 slim_int in_cache_mode, slim_int in_flag, slim_int *out_cache_type)
{
	THTTPChannelClass *classe;
	THTTPCacheKey key;
	TContentCoreSpecInfo htc_info, psc_info, *info;
	TPageSaveCache *self;
	slim_time htc_time, psc_time, present_time, expire_time;
	slim_int htc_type, psc_type, type, retriever;
	slim_opaque htc_item_id, psc_item_id, item_id;
	slim_bool by_history, resolve_redirect_url;
	slim_bool use_http_cache, collect_mode, ok, collected;
	slim_bool htc_is_looked_up, psc_is_looked_up, cache_is_looked_up, use_cache;

	SLIM_PTR_UNINITIALIZE(info);
	SLIM_INT_UNINITIALIZE(type);
	SLIM_OPAQUE_UNINITIALIZE(htc_item_id);
	SLIM_OPAQUE_UNINITIALIZE(psc_item_id);
	SLIM_OPAQUE_UNINITIALIZE(item_id);
	SLIM_BOOL_UNINITIALIZE(psc_is_looked_up);
	SLIM_STRUCT_UNINITIALIZE(htc_info);
	SLIM_STRUCT_UNINITIALIZE(psc_info);

	SLIM_ENTER(PageSaveCache_DetermineRetriever);

	classe = (THTTPChannelClass *)in_class;
	self = PageSaveCache_GetSelfFromHTTPChannelClass(classe);
	use_http_cache = slim_true;
	collect_mode = slim_false;
	if (self) {
		SLIM_ASSERT(self->fMode & SLIM_PSCACHE_MODE_FLAG_USE_PSCACHE);
		if (!(self->fMode & SLIM_PSCACHE_MODE_FLAG_USE_HTTPCACHE))
			use_http_cache = slim_false;
		if (self->fMode & SLIM_PSCACHE_MODE_FLAG_FOR_COLLECTING)
			collect_mode = slim_true;
	}

	if ((in_cache_mode == SLIM_CONTENT_CACHE_NOCACHE)
		|| (in_cache_mode == SLIM_CONTENT_CACHE_NETONLY)
		|| ((in_cache_mode != SLIM_CONTENT_CACHE_CACHEONLY) &&
			(in_cache_mode != SLIM_CONTENT_CACHE_CACHEFIRST) &&
			!collect_mode &&
			TURLString_IsHTTPS(in_url) &&
			!HTTPChannel_IsLookupHTTPSCache(classe))) {
		/* NOCACHE or NETONLY or (Not CACHEONLY and Not CACHEFIRST and Not COLLECT and HTTPS) */
		if (out_cache_type)
			*out_cache_type = SLIM_CONTENT_CACHE_TYPE_NONE;
		return SLIM_CONTENT_RETRIEVER_CHANNEL;
	}

	/* cache lookup */
	key.fURL = in_url;
	key.fMethod = in_method;
	key.fPostData = in_post_data;
	by_history = (in_flag & SLIM_RETRIEVER_FLAG_BY_HISTORY);
	resolve_redirect_url = (in_flag & SLIM_RETRIEVER_FLAG_RESOLVE_REDIRECT_URL);
	ok = collected = slim_false;
	if (in_flag & SLIM_RETRIEVER_FLAG_WITHOUT_CACHE) {
		type = SLIM_CONTENT_CACHE_TYPE_NONE;
		item_id = slim_nil;
		cache_is_looked_up = use_cache = slim_false;
	} else {
		htc_type = SLIM_CONTENT_CACHE_TYPE_HTTPCACHE;
		if (use_http_cache) {
			htc_is_looked_up = (*classe->fFindCacheProc)(classe,
				&key, resolve_redirect_url, &htc_type, &htc_item_id);
			if (htc_is_looked_up) {
				ok = (*classe->fGetCoreSpecInfoProc)(classe, htc_type, htc_item_id, &htc_info);
				if (!ok)
					return SLIM_E_NOMEM;
			}
		} else {
			htc_is_looked_up = slim_false;
		}

		psc_type = SLIM_CONTENT_CACHE_TYPE_PAGESAVECACHE;
		if (collect_mode && self) {
			/* at first, try lookup with resolving redirect (as cache only) */
			/* if found info is already collected, use it */
			psc_is_looked_up = (*classe->fFindCacheProc)(classe,
				&key, slim_true, &psc_type, &psc_item_id);
			if (psc_is_looked_up)
				collected = TPageSaveCache_CheckCollected(self, (slim_pix)psc_item_id);
		}
		if (!collected) {
			psc_is_looked_up = (*classe->fFindCacheProc)(classe,
				&key, resolve_redirect_url, &psc_type, &psc_item_id);
		}
		if (psc_is_looked_up) {
			ok = (*classe->fGetCoreSpecInfoProc)(classe, psc_type, psc_item_id, &psc_info);
			if (!ok) {
				if (htc_is_looked_up) {
					(*classe->fTidyCoreSpecInfoProc)(classe, htc_type, htc_item_id, &htc_info);
				}
				return SLIM_E_NOMEM;
			}
		}

		cache_is_looked_up = use_cache = slim_true;
		if (htc_is_looked_up) {
			if (psc_is_looked_up) {
				TContentCoreSpecInfo_Time(&htc_info, &htc_time);
				TContentCoreSpecInfo_Time(&psc_info, &psc_time);
				if (slim_time_cmp_greater_than(&psc_time, &htc_time)) {
					(*classe->fTidyCoreSpecInfoProc)(classe, htc_type, htc_item_id, &htc_info);
					type = psc_type;
					item_id = psc_item_id;
					info = &psc_info;
				} else {
					(*classe->fTidyCoreSpecInfoProc)(classe, psc_type, psc_item_id, &psc_info);
					type = htc_type;
					item_id = htc_item_id;
					info = &htc_info;
				}
			} else {
				type = htc_type;
				item_id = htc_item_id;
				info = &htc_info;
			}
		} else {
			if (psc_is_looked_up) {
				type = psc_type;
				item_id = psc_item_id;
				info = &psc_info;
			} else {
				cache_is_looked_up = use_cache = slim_false;
			}
		}
	}

	if (collect_mode &&
		!collected &&
		TURLString_IsHTTPS(in_url) &&
		!HTTPChannel_IsLookupHTTPSCache(classe)) {
		/* COLLECT mode and not collected yet and HTTPS */
		if (out_cache_type)
			*out_cache_type = SLIM_CONTENT_CACHE_TYPE_NONE;
		if (cache_is_looked_up)
			(*classe->fTidyCoreSpecInfoProc)(classe, type, item_id, info);
		return SLIM_CONTENT_RETRIEVER_CHANNEL;
	}
	
	if (!by_history
		&& ok
		&& (!collect_mode || !collected)
		&& in_cache_mode != SLIM_CONTENT_CACHE_CACHEONLY
		&& TContentCoreSpecInfo_IsHistoryOnly(info))
		use_cache = slim_false;
	if (!use_cache) {
		if (in_cache_mode == SLIM_CONTENT_CACHE_CACHEONLY)
			retriever = SLIM_CONTENT_RETRIEVER_NONE;
		else
			retriever = SLIM_CONTENT_RETRIEVER_CHANNEL;
	} else {
		HTTP_CHANNEL_STATS_INC_CACHE_HITS(classe);
		TContentCoreSpecInfo_Expires(info, &expire_time);
		if (in_cache_mode == SLIM_CONTENT_CACHE_CACHEONLY) {
			retriever = SLIM_CONTENT_RETRIEVER_CACHE;
		} else if (TContentCoreSpecInfo_IsPartial(info)) {
			retriever = SLIM_CONTENT_RETRIEVER_VALIDATOR;
		} else if (collect_mode && collected) {
			retriever = SLIM_CONTENT_RETRIEVER_CACHE;
		} else if (!by_history && TContentCoreSpecInfo_ExpireType(info) == SLIM_CONTENT_EXPIRE_MUST_REVALIDATE) {
			retriever = SLIM_CONTENT_RETRIEVER_VALIDATOR;
		} else if (in_cache_mode == SLIM_CONTENT_CACHE_CACHEFIRST) {
			retriever = SLIM_CONTENT_RETRIEVER_CACHE;
		} else if (in_cache_mode == SLIM_CONTENT_CACHE_NETFIRST_ONCE
				   && TContentCoreSpecInfo_IsValidatedPerSession(info)) {
			retriever = SLIM_CONTENT_RETRIEVER_CACHE;
		} else if (in_cache_mode == SLIM_CONTENT_CACHE_REVALIDATE) {
			retriever = SLIM_CONTENT_RETRIEVER_VALIDATOR;
		} else if (TContentCoreSpecInfo_IsExpired(info)) {
			retriever = SLIM_CONTENT_RETRIEVER_VALIDATOR;
		} else if (TContentCoreSpecInfo_ExpireType(info) != SLIM_CONTENT_EXPIRE_VALID) {
			/* expiration time is not specified */
			retriever = SLIM_CONTENT_RETRIEVER_VALIDATOR;
		} else if (slim_time_currenttime(&present_time)
				   && slim_time_cmp_less_than_equal(&present_time, &expire_time)) {
			/* not expired */
			retriever = SLIM_CONTENT_RETRIEVER_CACHE;
		} else {
			/* expired */
			retriever = SLIM_CONTENT_RETRIEVER_VALIDATOR;
		}
	}

	if (in_method == SLIM_CONTENT_METHOD_POST && retriever == SLIM_CONTENT_RETRIEVER_VALIDATOR)
		retriever = SLIM_CONTENT_RETRIEVER_CHANNEL;

	if (out_cache_type) {
		if (retriever == SLIM_CONTENT_RETRIEVER_CHANNEL
			|| retriever == SLIM_CONTENT_RETRIEVER_NONE) {
			*out_cache_type = SLIM_CONTENT_CACHE_TYPE_NONE;
		} else {
			*out_cache_type = type;
		}
	}

	if (cache_is_looked_up)
		(*classe->fTidyCoreSpecInfoProc)(classe, type, item_id, info);
	return retriever;
}

static slim_bool
PageSaveCache_FindCache(THTTPChannelClass *in_class, THTTPCacheKey *in_key,
						slim_bool in_resolve_redirect_url,
						slim_int *inout_cache_type, slim_opaque *out_cache_item_id)
{
	TPageSaveCache *self;
	slim_pix pix;

	SLIM_ENTER(PageSaveCache_FindCache);

	if ((*inout_cache_type & SLIM_CONTENT_CACHE_TYPE_MASK) != SLIM_CONTENT_CACHE_TYPE_PAGESAVECACHE)
		return HTTPChannel_FindCache(in_class, in_key, in_resolve_redirect_url, inout_cache_type, out_cache_item_id);

	self = PageSaveCache_GetSelfFromHTTPChannelClass(in_class);
	if (self) {
		pix = TPageSaveCache_FindInfoPixByURL(self, in_key->fURL, in_resolve_redirect_url);
		if (out_cache_item_id)
			*out_cache_item_id = (slim_opaque)pix;
		return (pix == slim_pix_nil) ? slim_false : slim_true;
	} else {
		SLIM_ASSERT(slim_false);
		if (out_cache_item_id)
			*out_cache_item_id = slim_nil;
		return slim_false;
	}
}

static slim_bool
PageSaveCache_GetCoreSpecInfo(THTTPChannelClass *in_class, slim_int in_cache_type,
							  slim_opaque in_cache_item_id, TContentCoreSpecInfo *out_info)
{
	TPageSaveCache *self;
	TPageSaveCacheInfo *psc_info;

	SLIM_ENTER(PageSaveCache_GetCoreSpecInfo);

	if ((in_cache_type & SLIM_CONTENT_CACHE_TYPE_MASK) != SLIM_CONTENT_CACHE_TYPE_PAGESAVECACHE)
		return HTTPChannel_GetCoreSpecInfo(in_class, in_cache_type, in_cache_item_id, out_info);

	self = PageSaveCache_GetSelfFromHTTPChannelClass(in_class);
	if (self) {
		psc_info = TPageSaveCache_LocateInfo(self, (slim_pix)in_cache_item_id);
		TPageSaveCacheInfo_GetCoreSpecInfo(psc_info, out_info);
		TPageSaveCache_UnlocateInfo(self, (slim_pix)in_cache_item_id);
	} else {
		SLIM_ASSERT(slim_false);
	}
	return slim_true;
}

static void
PageSaveCache_TidyCoreSpecInfo(THTTPChannelClass *in_class, slim_int in_cache_type,
							   slim_opaque in_cache_item_id, TContentCoreSpecInfo *in_info)
{
	SLIM_ENTER(PageSaveCache_TidyCoreSpecInfo);

	if ((in_cache_type & SLIM_CONTENT_CACHE_TYPE_MASK) != SLIM_CONTENT_CACHE_TYPE_PAGESAVECACHE) {
		HTTPChannel_TidyCoreSpecInfo(in_class, in_cache_type, in_cache_item_id, in_info);
		return;
	}

	/* DO NOT finalize CoreSpecInfo because it is shallow-copied */
	return;
}

static slim_bool
PageSaveCache_UseOrStickCache(iTHTTPChannel *iself, slim_int in_delta, slim_bool *out_stick)
{
	SLIM_ENTER(PageSaveCache_UseOrStickCache);

	if ((iself->fCacheType & SLIM_CONTENT_CACHE_TYPE_MASK) != SLIM_CONTENT_CACHE_TYPE_PAGESAVECACHE)
		return iTHTTPChannel_UseOrStickCache(iself, in_delta, out_stick);

	/* cannot stick */
	if (out_stick != slim_nil) {
		*out_stick = slim_false;
	}

	return slim_true;
}

static slim_int
PageSaveCache_ReadCache(iTHTTPChannel *iself, slim_bool in_resolve_redirect_url, slim_bool in_validated)
{
	THTTPChannelClass *http_class;
	TPageSaveCache *self;
	slim_int err;
	slim_pix info_pix;

	SLIM_ENTER(PageSaveCache_ReadCache);

	if ((iself->fCacheType & SLIM_CONTENT_CACHE_TYPE_MASK) != SLIM_CONTENT_CACHE_TYPE_PAGESAVECACHE)
		return iTHTTPChannel_ReadCache(iself, in_resolve_redirect_url, in_validated);

	http_class = (THTTPChannelClass *)(iself->fBase.fClass);
	self = PageSaveCache_GetSelfFromHTTPChannelClass(http_class);
	if (self) {
		if (in_validated) {
			err = TPageSaveCache_ReadContentSpec(self, http_class->fContentClass,
				iself->fURL, iself->fMethod, TContentSpec_PostData(iself->fContentSpec), iself->fContentSpec, in_resolve_redirect_url);
			if (err == SLIM_E_OK) {
				/*
					Ugh!: in validating, (slim_pix)iself->fCacheItemID, which is set at DetermineRetriever,
					may be invalid by re-analizing pagesave file, so that info pix must be searched again.
				*/
				info_pix = TPageSaveCache_FindInfoPixByURL(self, iself->fURL, in_resolve_redirect_url);
				SLIM_ASSERT(info_pix != slim_pix_nil);
				TPageSaveCache_SetValidatedPerSession(self, info_pix, slim_true);
			}
		} else {
			if (self->fMode & SLIM_PSCACHE_MODE_FLAG_FOR_COLLECTING) {
				SLIM_ASSERT(iself->fCacheItemID != slim_nil);
				if (TPageSaveCache_CheckCollected(self, (slim_pix)iself->fCacheItemID))
					in_resolve_redirect_url = slim_true;
			}
			err = TPageSaveCache_ReadContentSpec(self, http_class->fContentClass,
				iself->fURL, iself->fMethod, TContentSpec_PostData(iself->fContentSpec), iself->fContentSpec, in_resolve_redirect_url);
		}
	} else {
		SLIM_ASSERT(slim_false);
		err = SLIM_E_NOTFOUND;
	}
	if (err == SLIM_E_OK && in_validated)
		TContentSpec_SetValidatedPerSession(iself->fContentSpec, slim_true);
	return err;
}

static slim_int
PageSaveCache_DeleteCache(iTHTTPChannel *iself)
{
	SLIM_ENTER(PageSaveCache_DeleteCache);

	if ((iself->fCacheType & SLIM_CONTENT_CACHE_TYPE_MASK) != SLIM_CONTENT_CACHE_TYPE_PAGESAVECACHE)
		return iTHTTPChannel_DeleteCache(iself);

	return SLIM_E_GENERIC;
}

/* API */

SLIM_API void
TBrowser_SetPageSaveCacheMode(TBrowser *self, slim_int in_mode)
{
	SLIM_ENTER(TBrowser_SetPageSaveCacheMode);

	TPageSaveCache_SetMode(&self->fPageSaveCache, in_mode);
}

SLIM_API void
TBrowser_PageSaveInfoSetNotifyCache(TBrowser *self, TBrowserPageSaveInfo *in_info,
									slim_char *in_filename, slim_int in_len)
{
	TBrowserPageSaveInfo_SetNotificationReceiver(in_info, (slim_opaque)(&self->fPageSaveCache));
	TBrowserPageSaveInfo_SetNtfyItemCompletedProc(in_info, PageSaveCache_NotifyPageSaveItem);
	TBrowserPageSaveInfo_SetNtfyAliasURLProc(in_info, PageSaveCache_NotifyAliasURL);
	TBrowserPageSaveInfo_SetNtfyFileNameProc(in_info, PageSaveCache_NotifyFileName);
	TBrowserPageSaveInfo_SetDoNotRealizeContent(in_info);
	TBrowserPageSaveInfo_SetFileName(in_info, in_filename, in_len);
}

SLIM_API TURLString
TBrowser_PageSaveCacheGetURLByFileName(TBrowser *self, slim_char *in_filename, slim_int in_len)
{
	TFixedString filename;
	TURLString url;

	filename = FixedString_NewSS(in_filename, in_len);
	if (!filename)
		return slim_nil;
	url = TPageSaveCache_GetURLByFileName(&self->fPageSaveCache, filename);
	TFixedString_Delete(filename);
	return url;
}

SLIM_API slim_bool
TBrowser_PageSaveCacheRemoveByFileName(TBrowser *self, slim_char *in_filename, slim_int in_len)
{
	TFixedString filename;

	filename = FixedString_NewSS(in_filename, in_len);
	if (!filename)
		return slim_false;
	TPageSaveCache_RemoveAllInfoByFileName(&self->fPageSaveCache, filename);
	TFixedString_Delete(filename);
	return slim_true;
}

SLIM_API slim_bool
TBrowser_PageSaveCacheUpdateFileName(TBrowser *self, slim_char *in_old_filename, slim_int in_old_len,
									 slim_char *in_new_filename, slim_int in_new_len)
{
	TFixedString old_filename, new_filename;
	slim_bool ok = slim_false;

	old_filename = FixedString_NewSS(in_old_filename, in_old_len);
	new_filename = FixedString_NewSS(in_new_filename, in_new_len);
	if (old_filename && new_filename)
		ok = TPageSaveCache_UpdateFileName(&self->fPageSaveCache, old_filename, new_filename);
	if (old_filename)
		TFixedString_Delete(old_filename);
	if (new_filename)
		TFixedString_Delete(new_filename);
	return ok;
}

SLIM_API slim_bool
TBrowser_PageSaveCacheSetFileIdentifier(TBrowser *self, slim_char *in_filename, slim_int in_len,
										slim_int in_val)
{
	TFixedString filename;

	filename = FixedString_NewSS(in_filename, in_len);
	if (!filename)
		return slim_false;
	TPageSaveCache_SetFileIdentifier(&self->fPageSaveCache, filename, in_val);
	TFixedString_Delete(filename);
	return slim_true;
}

slim_bool
TPageSaveCache_InitContentSpecFactory(TPageSaveCache *self, TContentClass *in_class, TContentSpecFactory *out_factory)
{
	SLIM_ENTER(TPageSaveCache_InitContentSpecFactory);

	return TContentSpecFactory_Initialize(out_factory, in_class, PageSaveCache_PrepareContentSpec, (slim_opaque)self);
}

slim_bool
TPageSaveCache_Initialize(TPageSaveCache *self, TBrowserPageSaveInfoClass *in_infocls, TContentClass *in_content_class)
{
	SLIM_ENTER(TPageSaveCache_Initialize);

	/* SLIM_FROM_PUSH(SLIM_CHANNEL_FROM_PAGESAVE_CACHE); */
	if (!TPageSaveCache_TreeInitialize(self)) {
		/* SLIM_FROM_POP(); */
		return slim_false;
	}
	/* SLIM_FROM_POP(); */

	self->fRoot = TPageSaveCache_NewItem(self, 1);
	if (self->fRoot == slim_pix_nil) {
		TPageSaveCache_TreeFinalize(self);
		return slim_false;
	}

	THash_Initialize(&self->fHash, SLIM_CONFIG_PAGESAVE_CACHE_HASHSIZE,
					 SLIM_OFFSETOF(TPageSaveCacheEntry, fHashNext),
					 (slim_opaque)&self->fTree, slim_nil,
					 TPageSaveCacheEntry_GetHashKey, TPageSaveCacheEntry_ItemHash,
					 TPageSaveCacheEntry_ExtHash, TPageSaveCacheEntry_HashEqual,
					 TPageSaveCacheEntry_HashLock, TPageSaveCacheEntry_HashUnlock,
					 &self->fHashTable[0]);

	self->fGetFileIdentifierProc = slim_nil;
	self->fNotifyFileIdentifierProc = slim_nil;
	self->fMode = SLIM_PSCACHE_MODE_DISABLE;
	self->fPageSaveInfoClass = in_infocls;
	self->fContentClass = in_content_class;
	self->fHTTPChannelClass = slim_nil;	/* Ugh!: */

	self->fPSCCallbackTable.fDetermineRetrieverProc = PageSaveCache_DetermineRetriever;
	self->fPSCCallbackTable.fFindCacheProc = PageSaveCache_FindCache;
	self->fPSCCallbackTable.fGetCoreSpecInfoProc = PageSaveCache_GetCoreSpecInfo;
	self->fPSCCallbackTable.fTidyCoreSpecInfoProc = PageSaveCache_TidyCoreSpecInfo;
	self->fPSCCallbackTable.fUseOrStickCacheProc = PageSaveCache_UseOrStickCache;
	self->fPSCCallbackTable.fReadCacheProc = PageSaveCache_ReadCache;
	self->fPSCCallbackTable.fDeleteCacheProc = PageSaveCache_DeleteCache;

	self->fPrevItemPix = slim_pix_nil;

	return slim_true;
}

void
TPageSaveCache_Finalize(TPageSaveCache *self)
{
	SLIM_ENTER(TPageSaveCache_Finalize);

	TPageSaveCache_MakeEmpty(self);
	TPageSaveCache_TreeFinalize(self);
	THash_Finalize(&self->fHash);
}

void
TPageSaveCache_SetHTTPChannelClass(TPageSaveCache *self, THTTPChannelClass *in_http_channel_class)
{
	SLIM_ENTER(TPageSaveCache_SetHTTPChannelClass);

	self->fHTTPChannelClass = in_http_channel_class;
	self->fDefaultCallbackTable.fDetermineRetrieverProc = in_http_channel_class->fBase.fDetermineRetrieverProc;
	self->fDefaultCallbackTable.fFindCacheProc = in_http_channel_class->fFindCacheProc;
	self->fDefaultCallbackTable.fGetCoreSpecInfoProc = in_http_channel_class->fGetCoreSpecInfoProc;
	self->fDefaultCallbackTable.fTidyCoreSpecInfoProc = in_http_channel_class->fTidyCoreSpecInfoProc;
	self->fDefaultCallbackTable.fUseOrStickCacheProc = in_http_channel_class->fUseOrStickCacheProc;
	self->fDefaultCallbackTable.fReadCacheProc = in_http_channel_class->fReadCacheProc;
	self->fDefaultCallbackTable.fDeleteCacheProc = in_http_channel_class->fDeleteCacheProc;
}

void
TPageSaveCache_SetMode(TPageSaveCache *self, slim_int in_mode)
{
	TPageSaveCacheHTTPCallbackTable *table;

	SLIM_ENTER(TPageSaveCache_SetMode);

	if ((self->fMode & SLIM_PSCACHE_MODE_FLAG_FOR_COLLECTING)
		|| (in_mode & SLIM_PSCACHE_MODE_FLAG_FOR_COLLECTING))
		TPageSaveCache_ClearCollected(self);
	self->fMode = in_mode;
	if (self->fHTTPChannelClass == slim_nil)
		return;	/* Ugh!: */
	if (self->fMode == SLIM_PSCACHE_MODE_DISABLE)
		table = &self->fDefaultCallbackTable;
	else
		table = &self->fPSCCallbackTable;
	self->fHTTPChannelClass->fBase.fDetermineRetrieverProc = table->fDetermineRetrieverProc;
	self->fHTTPChannelClass->fFindCacheProc = table->fFindCacheProc;
	self->fHTTPChannelClass->fGetCoreSpecInfoProc = table->fGetCoreSpecInfoProc;
	self->fHTTPChannelClass->fTidyCoreSpecInfoProc = table->fTidyCoreSpecInfoProc;
	self->fHTTPChannelClass->fUseOrStickCacheProc = table->fUseOrStickCacheProc;
	self->fHTTPChannelClass->fReadCacheProc = table->fReadCacheProc;
	self->fHTTPChannelClass->fDeleteCacheProc = table->fDeleteCacheProc;
}

void
TPageSaveCache_TidyEntry(TPageSaveCache *self, TPageSaveCacheEntry *in_entry, slim_bool in_new)
{
	SLIM_ENTER(TPageSaveCache_TidyEntry);

	if (in_entry->fURL) {
		if (!in_new)
			TURLString_Delete(in_entry->fURL);
		in_entry->fURL = slim_nil;
	}
}

void
TPageSaveCache_TidyInfo(TPageSaveCache *self, TPageSaveCacheInfo *in_info, slim_bool in_new)
{
	TPageSaveCacheInfo *info;

	SLIM_ENTER(TPageSaveCache_TidyInfo);

	if (!in_new) {
		if (in_info->fFileName)
			TFixedString_Delete(in_info->fFileName);
		if (in_info->fSameFilePrevInfoPix) {
			info = TPageSaveCache_LocateInfo(self, in_info->fSameFilePrevInfoPix);
			SLIM_ASSERT(info != in_info);
			info->fSameFileNextInfoPix = in_info->fSameFileNextInfoPix;
			TPageSaveCache_UnlocateInfo(self, in_info->fSameFilePrevInfoPix);
		}
		if (in_info->fSameFileNextInfoPix) {
			info = TPageSaveCache_LocateInfo(self, in_info->fSameFileNextInfoPix);
			SLIM_ASSERT(info != in_info);
			info->fSameFilePrevInfoPix = in_info->fSameFilePrevInfoPix;
			TPageSaveCache_UnlocateInfo(self, in_info->fSameFileNextInfoPix);
		}

		if (in_info->fValidatorETag)
			TString_Delete(in_info->fValidatorETag);
		if (in_info->fValidatorDate)
			TString_Delete(in_info->fValidatorDate);
	}
	in_info->fFlag = SLIM_FLAG_NONE;
	in_info->fFileName = slim_nil;
	in_info->fFileIdentifier = 0;
	in_info->fFormat = SLIM_PAGESAVE_FORMAT_SLIM;
	in_info->fSameFilePrevInfoPix = slim_pix_nil;
	in_info->fSameFileNextInfoPix = slim_pix_nil;
	in_info->fItemStart = -1;
	in_info->fItemEnd = -1;
	in_info->fVisitTime.day = 0;
	in_info->fVisitTime.msec = 0;
	in_info->fExpireTime.day = 0;
	in_info->fExpireTime.msec = 0;
	in_info->fStatusCode = -1;
	in_info->fContentLength = -1;
	in_info->fValidatorETag = slim_nil;
	in_info->fValidatorDate = slim_nil;
}

slim_pix
TPageSaveCache_FindInfoByURL(TPageSaveCache *self, TURLString in_url,
							 slim_bool in_resolve_redirect_url, TPageSaveCacheInfo *out_info)
{
	slim_pix info_pix;

	SLIM_ENTER(TPageSaveCache_FindInfoByURL);

	info_pix = TPageSaveCache_FindInfoPixByURL(self, in_url, in_resolve_redirect_url);
	if (info_pix == slim_pix_nil)
		return slim_pix_nil;
	if (out_info)
		TPageSaveCache_GetCacheInfo(self, info_pix, out_info);
	return info_pix;
}

TURLString
TPageSaveCache_GetURLByFileName(TPageSaveCache *self, TFixedString in_filename)
{
	TPageSaveCacheEntry *entry;
	TPageSaveCacheInfo *info;
	TURLString url;
	slim_pix entry_pix, info_pix, prev_info_pix, cur_info_pix;

	SLIM_ENTER(TPageSaveCache_GetURLByFileName);

	entry_pix = TPageSaveCache_FirstChild(self, self->fRoot);
	info_pix = slim_pix_nil;
	while (entry_pix != slim_pix_nil) {
		info_pix = TPageSaveCache_FindInfoByFileName(self, entry_pix, in_filename, info_pix);
		if (info_pix != slim_pix_nil)
			break;
		entry_pix = TPageSaveCache_Next(self, entry_pix);
	}
	if (info_pix == slim_pix_nil)
		return slim_nil;

	cur_info_pix = info_pix;
	for (;;) {
		info = TPageSaveCache_LocateInfo(self, cur_info_pix);
		prev_info_pix = info->fSameFilePrevInfoPix;
		TPageSaveCache_UnlocateInfo(self, cur_info_pix);
		if (prev_info_pix == slim_pix_nil)
			break;
		cur_info_pix = prev_info_pix;
		if (cur_info_pix == info_pix) {
			SLIM_ASSERT(slim_false);
			return slim_nil;
		}
	}
	entry_pix = TPageSaveCache_Parent(self, cur_info_pix);
	entry = TPageSaveCache_LocateEntry(self, entry_pix);
	url = entry->fURL;
	TPageSaveCache_UnlocateEntry(self, entry_pix);
	return url;
}

void
TPageSaveCache_RemoveObsoleteInfo(TPageSaveCache *self, TFixedString in_filename, slim_int in_type)
{
	TPageSaveCacheInfo *info;
	slim_pix entry_pix, info_pix, prev_info_pix, next_info_pix;

	SLIM_ENTER(TPageSaveCache_RemoveObsoleteInfo);

	entry_pix = TPageSaveCache_FirstChild(self, self->fRoot);
	info_pix = slim_pix_nil;
retry:
	while (entry_pix != slim_pix_nil) {
		info_pix = TPageSaveCache_FindInfoByFileName(self, entry_pix, in_filename, info_pix);
		if (info_pix != slim_pix_nil)
			break;
		entry_pix = TPageSaveCache_Next(self, entry_pix);
	}
	if (info_pix == slim_pix_nil)
		return;

	info = TPageSaveCache_LocateInfo(self, info_pix);
	prev_info_pix = info->fSameFilePrevInfoPix;
	next_info_pix = info->fSameFileNextInfoPix;

	switch (in_type) {
	case SLIM_PSCACHE_OBSOLETE_PREPARE:
		info->fFlag |= SLIM_PSCACHE_FLAG_OBSOLETE;
		break;
	case SLIM_PSCACHE_OBSOLETE_REMOVE:
		if (!(info->fFlag & SLIM_PSCACHE_FLAG_OBSOLETE)) {
			TPageSaveCache_UnlocateInfo(self, info_pix);
			goto retry;
		}
		break;
	case SLIM_PSCACHE_OBSOLETE_CANCEL:
		info->fFlag &= ~SLIM_PSCACHE_FLAG_OBSOLETE;
		break;
	default:
		break;
	}
	TPageSaveCache_UnlocateInfo(self, info_pix);
	if (in_type == SLIM_PSCACHE_OBSOLETE_REMOVE)
		TPageSaveCache_RemoveInfo(self, info_pix, slim_true);
	while (prev_info_pix != slim_pix_nil) {
		info_pix = prev_info_pix;
		info = TPageSaveCache_LocateInfo(self, info_pix);
		prev_info_pix = info->fSameFilePrevInfoPix;
		switch (in_type) {
		case SLIM_PSCACHE_OBSOLETE_PREPARE:
			info->fFlag |= SLIM_PSCACHE_FLAG_OBSOLETE;
			break;
		case SLIM_PSCACHE_OBSOLETE_REMOVE:
			SLIM_ASSERT(info->fFlag & SLIM_PSCACHE_FLAG_OBSOLETE);
			break;
		case SLIM_PSCACHE_OBSOLETE_CANCEL:
			info->fFlag &= ~SLIM_PSCACHE_FLAG_OBSOLETE;
			break;
		default:
			break;
		}
		TPageSaveCache_UnlocateInfo(self, info_pix);
		if (in_type == SLIM_PSCACHE_OBSOLETE_REMOVE)
			TPageSaveCache_RemoveInfo(self, info_pix, slim_true);
	}
	while (next_info_pix != slim_pix_nil) {
		info_pix = next_info_pix;
		info = TPageSaveCache_LocateInfo(self, info_pix);
		next_info_pix = info->fSameFileNextInfoPix;
		switch (in_type) {
		case SLIM_PSCACHE_OBSOLETE_PREPARE:
			info->fFlag |= SLIM_PSCACHE_FLAG_OBSOLETE;
			break;
		case SLIM_PSCACHE_OBSOLETE_REMOVE:
			SLIM_ASSERT(info->fFlag & SLIM_PSCACHE_FLAG_OBSOLETE);
			break;
		case SLIM_PSCACHE_OBSOLETE_CANCEL:
			info->fFlag &= ~SLIM_PSCACHE_FLAG_OBSOLETE;
			break;
		default:
			break;
		}
		TPageSaveCache_UnlocateInfo(self, info_pix);
		if (in_type == SLIM_PSCACHE_OBSOLETE_REMOVE)
			TPageSaveCache_RemoveInfo(self, info_pix, slim_true);
	}
}

void
TPageSaveCache_RemoveAllInfoByFileName(TPageSaveCache *self, TFixedString in_filename)
{
	SLIM_ENTER(TPageSaveCache_RemoveAllInfoByFileName);

	TPageSaveCache_RemoveObsoleteInfo(self, in_filename, SLIM_PSCACHE_OBSOLETE_PREPARE);
	TPageSaveCache_RemoveObsoleteInfo(self, in_filename, SLIM_PSCACHE_OBSOLETE_REMOVE);
}

slim_bool
TPageSaveCache_UpdateFileName(TPageSaveCache *self, TFixedString in_old_filename, TFixedString in_new_filename)
{
	TPageSaveCacheInfo *info;
	TFixedString old_filename;
	slim_pix entry_pix, info_pix, prev_info_pix, next_info_pix;

	SLIM_ENTER(TPageSaveCache_UpdateFileName);

	entry_pix = TPageSaveCache_FirstChild(self, self->fRoot);
	info_pix = slim_pix_nil;
retry:
	while (entry_pix != slim_pix_nil) {
		info_pix = TPageSaveCache_FindInfoByFileName(self, entry_pix, in_old_filename, info_pix);
		if (info_pix != slim_pix_nil)
			break;
		entry_pix = TPageSaveCache_Next(self, entry_pix);
	}
	if (info_pix == slim_pix_nil)
		return slim_true;

	info = TPageSaveCache_LockInfo(self, info_pix);
	prev_info_pix = info->fSameFilePrevInfoPix;
	next_info_pix = info->fSameFileNextInfoPix;
	if (info->fFlag & SLIM_PSCACHE_FLAG_OBSOLETE) {
		TPageSaveCache_UnlockInfo(self, info_pix);
		goto retry;
	}
	old_filename = info->fFileName;
	info->fFileName = FixedString_NewFS(in_new_filename);
	if (!info->fFileName) {
		info->fFileName = old_filename;
		TPageSaveCache_UnlockInfo(self, info_pix);
		return slim_false;
	}
	TFixedString_Delete(old_filename);
	TPageSaveCache_UnlockInfo(self, info_pix);
	while (prev_info_pix != slim_pix_nil) {
		info_pix = prev_info_pix;
		info = TPageSaveCache_LockInfo(self, info_pix);
		prev_info_pix = info->fSameFilePrevInfoPix;
		SLIM_ASSERT(!(info->fFlag & SLIM_PSCACHE_FLAG_OBSOLETE));
		old_filename = info->fFileName;
		info->fFileName = FixedString_NewFS(in_new_filename);
		if (!info->fFileName) {
			info->fFileName = old_filename;
			TPageSaveCache_UnlockInfo(self, info_pix);
			return slim_false;
		}
		TFixedString_Delete(old_filename);
		TPageSaveCache_UnlockInfo(self, info_pix);
	}
	while (next_info_pix != slim_pix_nil) {
		info_pix = next_info_pix;
		info = TPageSaveCache_LockInfo(self, info_pix);
		next_info_pix = info->fSameFileNextInfoPix;
		SLIM_ASSERT(!(info->fFlag & SLIM_PSCACHE_FLAG_OBSOLETE));
		old_filename = info->fFileName;
		info->fFileName = FixedString_NewFS(in_new_filename);
		if (!info->fFileName) {
			info->fFileName = old_filename;
			TPageSaveCache_UnlockInfo(self, info_pix);
			return slim_false;
		}
		TFixedString_Delete(old_filename);
		TPageSaveCache_UnlockInfo(self, info_pix);
	}
	return slim_true;
}

void
TPageSaveCache_SetFileIdentifier(TPageSaveCache *self, TFixedString in_filename, slim_int in_val)
{
	TPageSaveCacheInfo *info;
	slim_pix entry_pix, info_pix, prev_info_pix, next_info_pix;

	SLIM_ENTER(TPageSaveCache_SetFileIdentifier);

	entry_pix = TPageSaveCache_FirstChild(self, self->fRoot);
	info_pix = slim_pix_nil;
retry:
	while (entry_pix != slim_pix_nil) {
		info_pix = TPageSaveCache_FindInfoByFileName(self, entry_pix, in_filename, info_pix);
		if (info_pix != slim_pix_nil)
			break;
		entry_pix = TPageSaveCache_Next(self, entry_pix);
	}
	if (info_pix == slim_pix_nil)
		return;

	info = TPageSaveCache_LocateInfo(self, info_pix);
	prev_info_pix = info->fSameFilePrevInfoPix;
	next_info_pix = info->fSameFileNextInfoPix;
	if (info->fFlag & SLIM_PSCACHE_FLAG_OBSOLETE) {
		TPageSaveCache_UnlocateInfo(self, info_pix);
		goto retry;
	}
	info->fFileIdentifier = in_val;
	TPageSaveCache_UnlocateInfo(self, info_pix);
	while (prev_info_pix != slim_pix_nil) {
		info_pix = prev_info_pix;
		info = TPageSaveCache_LocateInfo(self, info_pix);
		prev_info_pix = info->fSameFilePrevInfoPix;
		SLIM_ASSERT(!(info->fFlag & SLIM_PSCACHE_FLAG_OBSOLETE));
		info->fFileIdentifier = in_val;
		TPageSaveCache_UnlocateInfo(self, info_pix);
	}
	while (next_info_pix != slim_pix_nil) {
		info_pix = next_info_pix;
		info = TPageSaveCache_LocateInfo(self, info_pix);
		next_info_pix = info->fSameFileNextInfoPix;
		SLIM_ASSERT(!(info->fFlag & SLIM_PSCACHE_FLAG_OBSOLETE));
		info->fFileIdentifier = in_val;
		TPageSaveCache_UnlocateInfo(self, info_pix);
	}
}

slim_pix
TPageSaveCache_UpdateInfo(TPageSaveCache *self, TURLString in_url,
						  TPageSaveCacheInfo *in_info, slim_bool in_update_visit_time)
{
	TPageSaveCacheInfo *info, *prev_info;
	slim_pix entry_pix, info_pix;
	slim_time visit_time;
	TFixedString filename;
	TString validator_etag = slim_nil;
	TString validator_date = slim_nil;

	SLIM_ENTER(TPageSaveCache_UpdateInfo);

	if (!in_info || !in_info->fFileName) {
		SLIM_ASSERT(slim_false);
		return slim_pix_nil;
	}

	entry_pix = TPageSaveCache_FindEntry(self, in_url);
	if (entry_pix == slim_pix_nil)
		entry_pix = TPageSaveCache_AppendEntry(self, in_url);
	if (entry_pix == slim_pix_nil)
		return slim_pix_nil;

	info_pix = TPageSaveCache_FindInfoByInfo(self, entry_pix, in_info);
	if (info_pix == slim_pix_nil) {
		info_pix = TPageSaveCache_AppendInfo(self, entry_pix, in_info);
		if (info_pix != slim_pix_nil)
			return info_pix;
		if (TPageSaveCache_FirstChild(self, entry_pix) == slim_pix_nil)
			TPageSaveCache_RemoveEntry(self, entry_pix);
		return slim_pix_nil;
	}

	SLIM_ASSERT(!(in_info->fFlag & SLIM_PSCACHE_FLAG_OBSOLETE));
	info = TPageSaveCache_LockInfo(self, info_pix);

	filename = info->fFileName;
	info->fFileName = slim_nil;	/* keep filename */
	visit_time = in_update_visit_time ? in_info->fVisitTime : info->fVisitTime;
	TPageSaveCache_TidyInfo(self, info, slim_false);

	if (info->fValidatorETag)
		validator_etag = String_NewTS(info->fValidatorETag);	/* Ugh!: memory error */
	if (info->fValidatorDate)
		validator_date = String_NewTS(info->fValidatorDate);	/* Ugh!: memory error */

	info->fFlag = in_info->fFlag;
	info->fFileName = filename;
	info->fFileIdentifier = in_info->fFileIdentifier;
	info->fFormat = in_info->fFormat;
	info->fSameFilePrevInfoPix = in_info->fSameFilePrevInfoPix;
	info->fSameFileNextInfoPix = slim_pix_nil;
	info->fItemStart = in_info->fItemStart;
	info->fItemEnd = in_info->fItemEnd;
	info->fVisitTime = visit_time;
	info->fExpireTime = in_info->fExpireTime;
	info->fContentLength = in_info->fContentLength;
	info->fValidatorETag = validator_etag;
	info->fValidatorDate = validator_date;
	if (in_info->fSameFilePrevInfoPix != slim_pix_nil) {
		prev_info = TPageSaveCache_LocateInfo(self, in_info->fSameFilePrevInfoPix);
		SLIM_ASSERT(prev_info->fSameFileNextInfoPix == slim_pix_nil);
		prev_info->fSameFileNextInfoPix = info_pix;
		TPageSaveCache_UnlocateInfo(self, in_info->fSameFilePrevInfoPix);
	}

	if (self->fMode & SLIM_PSCACHE_MODE_FLAG_FOR_COLLECTING)
		info->fFlag |= SLIM_PSCACHE_FLAG_COLLECTED;

	TPageSaveCache_UnlockInfo(self, info_pix);
	return info_pix;
}

void
TPageSaveCache_MakeEmpty(TPageSaveCache *self)
{
	slim_pix entry_pix;

	SLIM_ENTER(TPageSaveCache_MakeEmpty);

	entry_pix = TPageSaveCache_FirstChild(self, self->fRoot);
	while (entry_pix != slim_pix_nil) {
		TPageSaveCache_RemoveEntry(self, entry_pix);
		entry_pix = TPageSaveCache_FirstChild(self, self->fRoot);
	}
}

SLIM_API void
TPageSaveCacheCookie_Initialize(TPageSaveCacheCookie *self)
{
	SLIM_ENTER(TPageSaveCacheCookie_Initialize);

	self->fCache = slim_nil;
	self->fState = SLIM_PAGESAVE_CACHE_STATE_START;
	self->fBasePath = slim_nil;
	self->fFileName = slim_nil;
	self->fVersion = 0;
	self->fFileIdentifier = 0;
	self->fHeadInfoPix = self->fCurInfoPix = slim_pix_nil;
}

SLIM_API void
TPageSaveCacheCookie_Finalize(TPageSaveCacheCookie *self)
{
	SLIM_ENTER(TPageSaveCacheCookie_Finalize);

	if (self->fBasePath)
		TString_Delete(self->fBasePath);
	if (self->fFileName)
		TFixedString_Delete(self->fFileName);
	TPageSaveCacheCookie_Initialize(self);
}

TFixedString
TPageSaveCacheCookie_NextFileName(TPageSaveCacheCookie *self, TPageSaveCache *in_cache)
{
	slim_pix head_pix;
	TPageSaveCacheInfo *info;

	SLIM_ENTER(TPageSaveCacheCookie_NextFileName);

	SLIM_ASSERT(self);
	if (self->fCache == slim_nil)
		self->fCache = in_cache;
	head_pix = TPageSaveCache_FindInfoByPix(in_cache, self->fHeadInfoPix);
	if (self->fFileName)
		TFixedString_Delete(self->fFileName);
	self->fState = SLIM_PAGESAVE_CACHE_STATE_START;
	self->fHeadInfoPix = self->fCurInfoPix = head_pix;
	if (head_pix == slim_pix_nil) {
		self->fFileName = slim_nil;
	} else {
		info = TPageSaveCache_LockInfo(in_cache, head_pix);
		SLIM_ASSERT(info->fFileName);
		self->fFileName = FixedString_NewFS(info->fFileName);
		TPageSaveCache_UnlockInfo(in_cache, head_pix);
	}
	if (self->fBasePath)
		TString_Delete(self->fBasePath);
	self->fBasePath = slim_nil;
	return self->fFileName;
}

SLIM_API slim_bool
TPageSaveCacheCookie_SetBasePath(TPageSaveCacheCookie *self, slim_char *in_s, slim_int in_len)
{
	TFixedString filename;
	slim_char *s;
	slim_int len;

	SLIM_ENTER(TPageSaveCacheCookie_SetBasePath);

	SLIM_ASSERT(self);
	if (self->fBasePath)
		TString_Delete(self->fBasePath);
	self->fBasePath = String_NewSS(in_s, in_len);

	if (self->fFileName) {
		filename = slim_nil;
		len = TFixedString_Length(self->fFileName);
		s = TFixedString_Lock(self->fFileName);
		if (slim_ss_prefix_ss(s, len, in_s, in_len))
			filename = FixedString_NewSS(s + in_len, len - in_len);
		TFixedString_Unlock(self->fFileName);
		if (filename) {
			TFixedString_Delete(self->fFileName);
			self->fFileName = filename;
		}
	}

	return (self->fBasePath ? slim_true : slim_false);
}

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_PSCache_Magic[] = {0xF1, 0xF0, 0xF0, 0xF0};

slim_int
TPageSaveCache_Serialize(TPageSaveCache *self, TPageSaveCacheCookie *in_cookie,
						 slim_byte *out_buf, slim_int in_len)
{
	TPageSaveCacheEntry *entry;
	TPageSaveCacheInfo *info;
	slim_pix entry_pix, info_pix, next_info_pix;
	slim_int total_len, filename_len, info_len, url_len, etag_len, date_len, prev_len;
	slim_char *rp;
	slim_byte *wp;
	slim_bool notify;

	SLIM_ENTER(TPageSaveCache_Serialize);

	SLIM_ASSERT(in_cookie);
	if (in_cookie->fCache == slim_nil)
		in_cookie->fCache = self;
	if (in_cookie->fHeadInfoPix == slim_pix_nil ||
		in_cookie->fState == SLIM_PAGESAVE_CACHE_STATE_END)
		return SLIM_E_OK;

	wp = out_buf;
	if (in_cookie->fState == SLIM_PAGESAVE_CACHE_STATE_START) {
		info_pix = in_cookie->fHeadInfoPix;
		SLIM_ASSERT(in_cookie->fFileName);
		filename_len = TFixedString_Length(in_cookie->fFileName);
		total_len = 8 + filename_len;
		if (out_buf) {
			if (total_len > in_len)
				return SLIM_E_WOULDBLOCK;
			slim_memcpy(wp, (slim_byte *)cSlim_PSCache_Magic, 4);
			wp += 4;
			SLIM_POKE_32_LE_UA(wp, filename_len);
			wp += 4;
			rp = TFixedString_Locate(in_cookie->fFileName);
			slim_memcpy(wp, rp, filename_len);
			TFixedString_Unlocate(in_cookie->fFileName);
			wp += filename_len;
			in_cookie->fState = SLIM_PAGESAVE_CACHE_STATE_ITEM;
		}
	} else {
		total_len = 0;
		info_pix = in_cookie->fCurInfoPix;
	}
	while (info_pix != slim_pix_nil) {
		info = TPageSaveCache_LocateInfo(self, info_pix);
		next_info_pix = info->fSameFileNextInfoPix;
		entry_pix = TPageSaveCache_Parent(self, info_pix);
		entry = TPageSaveCache_LocateEntry(self, entry_pix);

		prev_len = total_len;
		url_len = TURLString_Length(entry->fURL);
		etag_len = info->fValidatorETag ? TString_Length(info->fValidatorETag) : 0;
		date_len = info->fValidatorDate ? TString_Length(info->fValidatorDate) : 0;
		info_len = url_len + etag_len + date_len + 52;
		if (info->fFlag & SLIM_PSCACHE_FLAG_EXPIRES)
			info_len += 8;
		total_len += info_len;
		if (next_info_pix == slim_pix_nil)
			total_len += 4;	/* end mark */
		if (out_buf) {
			if (total_len > in_len) {
				TPageSaveCache_UnlocateEntry(self, entry_pix);
				TPageSaveCache_UnlocateInfo(self, info_pix);
				return (prev_len == 0) ? SLIM_E_WOULDBLOCK : prev_len;
			}
			SLIM_POKE_32_LE_UA(wp, info_len);
			wp += 4;
			SLIM_POKE_32_LE_UA(wp, url_len);
			wp += 4;
			SLIM_POKE_32_LE_UA(wp, etag_len);
			wp += 4;
			SLIM_POKE_32_LE_UA(wp, date_len);
			wp += 4;
			rp = TURLString_Locate(entry->fURL);
			slim_memcpy(wp, rp, url_len);
			TURLString_Unlocate(entry->fURL);
			wp += url_len;
		}
		TPageSaveCache_UnlocateEntry(self, entry_pix);

		if (info->fSameFilePrevInfoPix == slim_pix_nil) {
			notify = (out_buf == slim_nil && self->fNotifyFileIdentifierProc != slim_nil);
			in_cookie->fFileIdentifier = info->fFileIdentifier;
		} else {
			notify = slim_false;
			SLIM_ASSERT(in_cookie->fFileIdentifier == info->fFileIdentifier);
		}
		if (out_buf) {
			SLIM_POKE_32_LE_UA(wp, (info->fFlag & SLIM_PSCACHE_FLAG_SERIALIZE_MASK));
																wp += 4;
			SLIM_POKE_32_LE_UA(wp, info->fFileIdentifier);		wp += 4;
			SLIM_POKE_32_LE_UA(wp, info->fFormat);				wp += 4;
			SLIM_POKE_32_LE_UA(wp, info->fItemStart);			wp += 4;
			SLIM_POKE_32_LE_UA(wp, info->fItemEnd);				wp += 4;
			SLIM_POKE_32_LE_UA(wp, info->fVisitTime.day);		wp += 4;
			SLIM_POKE_32_LE_UA(wp, info->fVisitTime.msec);		wp += 4;
			SLIM_POKE_32_LE_UA(wp, info->fStatusCode);			wp += 4;
			SLIM_POKE_32_LE_UA(wp, info->fContentLength);		wp += 4;
			if (info->fFlag & SLIM_PSCACHE_FLAG_EXPIRES) {
				SLIM_POKE_32_LE_UA(wp, info->fExpireTime.day);	wp += 4;
				SLIM_POKE_32_LE_UA(wp, info->fExpireTime.msec);	wp += 4;
			}
			if (etag_len > 0) {
				rp = TString_Locate(info->fValidatorETag);
				slim_memcpy(wp, rp, etag_len);
				TString_Unlocate(info->fValidatorETag);
				wp += etag_len;
			}
			if (date_len > 0) {
				rp = TString_Locate(info->fValidatorDate);
				slim_memcpy(wp, rp, date_len);
				TString_Unlocate(info->fValidatorDate);
				wp += date_len;
			}
			if (next_info_pix == slim_pix_nil) {
				SLIM_POKE_32_LE_UA(wp, 0);	wp += 4;	/* end mark */
				in_cookie->fState = SLIM_PAGESAVE_CACHE_STATE_END;
			}
			in_cookie->fCurInfoPix = next_info_pix;
		}
		TPageSaveCache_UnlocateInfo(self, info_pix);
		if (notify)
			(*self->fNotifyFileIdentifierProc)(in_cookie->fFileName, in_cookie->fFileIdentifier);
		info_pix = next_info_pix;
	}
	return total_len;
}

slim_int
TPageSaveCache_Deserialize(TPageSaveCache *self, TPageSaveCacheCookie *in_cookie,
						   slim_byte *in_buf, slim_int in_len)
{
	TPageSaveCacheInfo info, *infop;
	slim_pix entry_pix, info_pix;
	slim_int total_len, filename_len, item_len, url_len, etag_len, date_len, err;
	slim_byte *p, *q;
	TString str, etag, date;
	TFixedString filename;
	TURLString url;

	SLIM_ENTER(TPageSaveCache_Deserialize);
	
	SLIM_ASSERT(in_buf && in_cookie);
	if (in_cookie->fCache == slim_nil)
		in_cookie->fCache = self;
	p = q = in_buf;
	total_len = in_len;

next_file:
	if (in_cookie->fState == SLIM_PAGESAVE_CACHE_STATE_START) {
		if (total_len < 4)
			goto finish;
		if (slim_memcmp(p, (slim_byte *)cSlim_PSCache_Magic, 4) == 0) {
			in_cookie->fVersion = 1;
			p += 4; total_len -= 4;
			if (total_len < 4)
				goto finish;
		} else {
			in_cookie->fVersion = 0;
		}
		filename_len = SLIM_PEEK_32_LE_UA(p);
		p += 4; total_len -= 4;
		if (filename_len <= 0)
			return SLIM_E_GENERIC;
		if (total_len < filename_len)
			goto finish;
		if (in_cookie->fBasePath) {
			str = String_NewTS(in_cookie->fBasePath);
			if (!str)
				return SLIM_E_NOMEM;
			else if (!TString_AppendSS(str, p, filename_len)) {
				TString_Delete(str);
				return SLIM_E_NOMEM;
			}
			filename = FixedString_NewTS(str);
			TString_Delete(str);
		} else {
			filename = FixedString_NewSS(p, filename_len);
		}
		if (!filename)
			return SLIM_E_NOMEM;
		info.fFlag = SLIM_FLAG_NONE;
		p += filename_len; total_len -= filename_len;
		if (in_cookie->fFileName)
			TFixedString_Delete(in_cookie->fFileName);
		in_cookie->fFileName = FixedString_NewFS(filename);
		if (!in_cookie->fFileName) {
			TFixedString_Delete(filename);
			return SLIM_E_NOMEM;
		}
		q = p;
		in_cookie->fState = SLIM_PAGESAVE_CACHE_STATE_ITEM;
	} else {
		SLIM_ASSERT(in_cookie->fFileName);
		filename = FixedString_NewFS(in_cookie->fFileName);
		if (!filename)
			return SLIM_E_NOMEM;
	}

	for (;;) {
		if (total_len < 4) {
			TFixedString_Delete(filename);
			goto finish;
		}
		item_len = SLIM_PEEK_32_LE_UA(p);
		p += 4; total_len -= 4;
		if (item_len == 0) {
			if (self->fNotifyFileIdentifierProc)
				(*self->fNotifyFileIdentifierProc)(filename, in_cookie->fFileIdentifier);
			TFixedString_Delete(filename);
			in_cookie->fState = SLIM_PAGESAVE_CACHE_STATE_START;
			in_cookie->fCurInfoPix = slim_pix_nil;
			q = p;
			goto next_file;
		}
		if (item_len < 0) {
			err = SLIM_E_GENERIC;
			goto error;
		}

		if (in_cookie->fVersion == 1) {
			if (total_len < 12) {
				TFixedString_Delete(filename);
				goto finish;
			}
			url_len		= SLIM_PEEK_32_LE_UA(p);	p += 4;
			etag_len	= SLIM_PEEK_32_LE_UA(p);	p += 4;
			date_len	= SLIM_PEEK_32_LE_UA(p);	p += 4;
			total_len -= 12;
			if (url_len <= 0 || etag_len < 0 || date_len < 0
				|| total_len < item_len - 16/* except len of item, url, etag and date */) {
				TFixedString_Delete(filename);
				goto finish;
			}
		} else {
			url_len = item_len;
			etag_len = 0;
			date_len = 0;
			item_len += 28;
			if (total_len < item_len - 4/* except len of url */) {
				TFixedString_Delete(filename);
				goto finish;
			}
		}

		etag = date = slim_nil;
		url = URLString_NewSS(p, url_len);
		if (url == slim_nil) {
			err = SLIM_E_NOMEM;
			goto error;
		}
		p += url_len; total_len -= url_len;
		TPageSaveCache_TidyInfo(self, &info, slim_true);
		info.fFileName = filename;
		info.fSameFilePrevInfoPix = in_cookie->fCurInfoPix;
		info.fSameFileNextInfoPix = slim_pix_nil;
		if (in_cookie->fVersion == 1) {
			info.fFlag = (SLIM_PEEK_32_LE_UA(p) & SLIM_PSCACHE_FLAG_SERIALIZE_MASK);
																	p += 4;
			total_len -= 4;
		} else {
			info.fFlag = SLIM_FLAG_NONE;
		}
		info.fFileIdentifier			= SLIM_PEEK_32_LE_UA(p);	p += 4;
		info.fFormat					= SLIM_PEEK_32_LE_UA(p);	p += 4;
		info.fItemStart					= SLIM_PEEK_32_LE_UA(p);	p += 4;
		info.fItemEnd					= SLIM_PEEK_32_LE_UA(p);	p += 4;
		info.fVisitTime.day				= SLIM_PEEK_32_LE_UA(p);	p += 4;
		info.fVisitTime.msec			= SLIM_PEEK_32_LE_UA(p);	p += 4;
		total_len -= 24;
		if (in_cookie->fVersion == 1) {
			info.fStatusCode			= SLIM_PEEK_32_LE_UA(p);	p += 4;
			info.fContentLength			= SLIM_PEEK_32_LE_UA(p);	p += 4;
			total_len -= 8;
			if (info.fFlag & SLIM_PSCACHE_FLAG_EXPIRES) {
				info.fExpireTime.day	= SLIM_PEEK_32_LE_UA(p);	p += 4;
				info.fExpireTime.msec	= SLIM_PEEK_32_LE_UA(p);	p += 4;
				total_len -= 8;
			}
			if (etag_len > 0) {
				etag = String_NewSS(p, etag_len);
				if (etag == slim_nil) {
					err = SLIM_E_NOMEM;
					goto item_error;
				}
				info.fValidatorETag = etag;
				p += etag_len; total_len -= etag_len;
			}
			if (date_len > 0) {
				date = String_NewSS(p, date_len);
				if (date == slim_nil) {
					err = SLIM_E_NOMEM;
					goto item_error;
				}
				info.fValidatorDate = date;
				p += date_len; total_len -= date_len;
			}
		}

		if (info.fSameFilePrevInfoPix == slim_pix_nil) {
			entry_pix = TPageSaveCache_FirstChild(self, self->fRoot);
			info_pix = slim_pix_nil;
retry:
			while (entry_pix != slim_pix_nil) {
				info_pix = TPageSaveCache_FindInfoByFileName(self, entry_pix, filename, info_pix);
				if (info_pix != slim_pix_nil)
					break;
				entry_pix = TPageSaveCache_Next(self, entry_pix);
			}
			if (info_pix == slim_pix_nil) {
				in_cookie->fFileIdentifier = info.fFileIdentifier;
			} else {
				infop = TPageSaveCache_LocateInfo(self, info_pix);
				if (infop->fFlag & SLIM_PSCACHE_FLAG_OBSOLETE) {
					TPageSaveCache_UnlocateInfo(self, info_pix);
					goto retry;
				}
				TPageSaveCache_UnlocateInfo(self, info_pix);
				/* already other same-file list exists: format error */
				SLIM_ASSERT(slim_false);
				err = SLIM_E_GENERIC;
				goto item_error;
			}
		} else if (in_cookie->fFileIdentifier != info.fFileIdentifier) {
			/* same file, but different identifier: format error */
			SLIM_ASSERT(slim_false);
			err = SLIM_E_GENERIC;
			goto item_error;
		}

		in_cookie->fCurInfoPix = TPageSaveCache_UpdateInfo(self, url, &info, slim_true);
		if (date)
			TString_Delete(date);
		if (etag)
			TString_Delete(etag);
		TURLString_Delete(url);
		if (in_cookie->fCurInfoPix == slim_pix_nil) {
			err = SLIM_E_NOMEM;
			goto error;
		}
		SLIM_ASSERT(p - q == item_len);
		q = p;
	}
finish:
	if (in_len == 0)
		return SLIM_E_OK;
	if (q == in_buf)
		return SLIM_E_WOULDBLOCK;
	else
		return q - in_buf;

item_error:
	if (date)
		TString_Delete(date);
	if (etag)
		TString_Delete(etag);
	TURLString_Delete(url);
error:
	TFixedString_Delete(filename);
	return err;
}

#ifdef SLIM_CONFIG_DEBUG
void
TPageSaveCache_DebugPrint(TPageSaveCache *self)
{
	TPageSaveCacheEntry *entry;
	TPageSaveCacheInfo *info;
	slim_char *s1, *s2;
	slim_pix entry_pix, info_pix;
	slim_char tm_buf[128];
	slim_date date;
	
	SLIM_DP(("------------ Start PageSaveCache dump --------------"));
	entry_pix = TPageSaveCache_FirstChild(self, self->fRoot);
	while (entry_pix) {
		entry = TPageSaveCache_LockEntry(self, entry_pix);
		s1 = TURLString_Lock(entry->fURL);
		SLIM_DP(("entry pix = %8x, url = %s", entry_pix, s1));
		TURLString_Unlock(entry->fURL);
		info_pix = TPageSaveCache_FirstChild(self, entry_pix);
		while (info_pix) {
			info = TPageSaveCache_LockInfo(self, info_pix);
			s1 = TFixedString_Lock(info->fFileName);
			SLIM_DP(("  info pix = %8x, filename = %s", info_pix, s1));
			TFixedString_Unlock(info->fFileName);
			slim_time_regiondate(&info->fVisitTime, &date);
			slim_time_format(tm_buf, 128, SLIM_T("%a, %d %b %Y %H:%M:%S GMT%Z"), &date);
			SLIM_DP(("      flag:%d, %8x <-> %8x, id:%d, format:%d, start:%d, end:%d, visit time:%s,",
				info->fFlag, info->fSameFilePrevInfoPix, info->fSameFileNextInfoPix,
				info->fFileIdentifier, info->fFormat, info->fItemStart, info->fItemEnd, tm_buf));
			slim_time_regiondate(&info->fExpireTime, &date);
			slim_time_format(tm_buf, 128, SLIM_T("%a, %d %b %Y %H:%M:%S GMT%Z"), &date);
			s1 = info->fValidatorDate ? TString_Lock(info->fValidatorDate) : SLIM_T("(nil)");
			s2 = info->fValidatorETag ? TString_Lock(info->fValidatorETag) : SLIM_T("(nil)");
			SLIM_DP(("      expire time:%s, status code: %d, len: %d last modified: %s, etag: %s",
				tm_buf, info->fStatusCode, info->fContentLength, s1, s2));
			if (info->fValidatorDate)
				TString_Unlock(info->fValidatorDate);
			if (info->fValidatorETag)
				TString_Unlock(info->fValidatorETag);
			TPageSaveCache_UnlockInfo(self, info_pix);
			info_pix = TPageSaveCache_Next(self, info_pix);
		}
		TPageSaveCache_UnlockEntry(self, entry_pix);
		entry_pix = TPageSaveCache_Next(self, entry_pix);
	}
	SLIM_DP(("------------ Finish PageSaveCache dump --------------"));
}
#endif

#endif /* SLIM_CONFIG_USE_PAGESAVE_CACHE */
