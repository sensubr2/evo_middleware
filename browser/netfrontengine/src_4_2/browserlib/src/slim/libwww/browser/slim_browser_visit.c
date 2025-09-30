/*
	slim_browser_visit.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

/* hash */
static slim_opaque
TBrowserVisitEntry_GetHashKey(void *in_located_item)
{
	return (slim_opaque)((TBrowserVisitEntry*)in_located_item)->fURL;
}

static slim_int
TBrowserVisitEntry_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	TURLString us = (TURLString)in_item_key;
	/* for safety */
	SLIM_ASSERT(us);
	if (us)
		return TURLString_Hash(us);
	return 0;
}

static slim_int
TBrowserVisitEntry_ExtHash(slim_opaque in_ext_key)
{
	return TBrowserVisitEntry_ItemHash(slim_nil, in_ext_key);
}

static slim_bool
TBrowserVisitEntry_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, slim_int in_full_hash)
{
	return TURLString_EqualUS((TURLString)in_item_key, (TURLString)in_ext_key);
}

static void *
TBrowserVisitEntry_HashLock(slim_opaque in_item_coll, slim_opaque in_item)
{
	return TSpecList_LocateItem((TSpecList*)in_item_coll, (slim_pix)in_item);
}

static void
TBrowserVisitEntry_HashUnlock(slim_opaque in_item_coll, slim_opaque in_item)
{
	TSpecList_UnlocateItem((TSpecList*)in_item_coll, (slim_pix)in_item);
}

/* function */

static void
TBrowserVisitEntry_Tidy(TBrowserVisitEntry *self, slim_bool in_new)
{
	SLIM_ENTER(TBrowserVisitEntry_Tidy);
	
	if (!in_new) {
		if (self->fURL)
			TURLString_Delete(self->fURL);
		if (self->fTitle)
			TString_Delete(self->fTitle);
	}
	self->fURL = slim_nil;
	self->fTitle = slim_nil;
	self->fCharSet = SLIM_CHARSET_UNKNOWN;
	self->fLastVisitTime.day = 0;
	self->fLastVisitTime.msec = 0;
	self->fRootDoc = slim_false;
}

slim_bool
TBrowserVisitEntry_IsExpired(TBrowserVisit *self, slim_time *in_visit_time)
{
	slim_time current;
	slim_int days;

	SLIM_ENTER(TBrowserVisitEntry_ShouldExpire);

	if (self->fClass->fDaysToExpire < 0)
		return slim_false;	/* never expire */
	if (self->fClass->fDaysToExpire == 0)
		return slim_true;	/* always expire */

	slim_time_currenttime(&current);
	days = current.day - in_visit_time->day;
	if (current.msec < in_visit_time->msec)
		days--;

	if (days >= self->fClass->fDaysToExpire)
		return slim_true;
	else
		return slim_false;
}

#define SLIM_BRVISIT_ADD_NOTIFY	0x00000001
#define SLIM_BRVISIT_ADD_APPEND	0x00000002

static slim_int
TBrowserVisit_AddEntry(TBrowserVisit *self, TBrowserVisitInfo *in_info, slim_int in_flag)
{
	slim_int err;
	slim_pix pix;
	TSpecList *list;
	THash *hash;
	slim_int hash_val;
	TBrowserVisitEntry *entry;
	TURLString url;
	TString title;

	list = &self->fList;
	hash = &self->fHash;
	url = slim_nil;
	title = slim_nil;
	pix = slim_pix_nil;
	err = SLIM_E_NOMEM;

#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(in_info->fURL != slim_nil);
#endif
	url = URLString_NewUS(in_info->fURL);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (url == slim_nil) {
		return SLIM_E_NOMEM;
	}
#endif
	if (in_info->fTitle != slim_nil) {
		title = String_NewTS(in_info->fTitle);
		if (title == slim_nil) {
			goto no_memory;
		}
	} else {
		title = slim_nil;
	}

	/* Create new item */
	if ((in_flag & SLIM_BRVISIT_ADD_APPEND) != 0) {
		pix = TSpecList_Append(list, slim_nil);
	} else {
		pix = TSpecList_Prepend(list, slim_nil);
	}
	if (pix == slim_pix_nil) {
		goto no_memory;
	}

	entry = TSpecList_LockItem(list, pix);
	TBrowserVisitEntry_Tidy(entry, slim_true);
	entry->fURL = url;
	entry->fTitle = title;
	entry->fCharSet = in_info->fTitleCharSet;
	entry->fLastVisitTime = in_info->fVisitTime;
	if ((in_info->fFlag & SLIM_BRVISIT_FLAG_ROOT_DOC) != 0) {
		entry->fRootDoc = slim_true;
	} else {
		entry->fRootDoc = slim_false;
	}
	if (!THash_Find1(hash, (slim_opaque)url, &hash_val)) {
		THash_Insert1(hash, (slim_opaque)pix, entry, hash_val);
	} else {
		SLIM_ASSERT(slim_false);
	}
	TSpecList_UnlockItem(list, pix);
	
#ifdef ASE_SLIM_CONFIG_VISIT_SYNC
	if ((in_flag & SLIM_BRVISIT_ADD_NOTIFY) != 0 && self->fNotifySyncProc != slim_nil) {
		err = (*self->fNotifySyncProc)(
			self, SLIM_BRVISIT_NOTIFY_ADD, pix, in_info, self->fNotifyAux);
		if (err != SLIM_E_OK) {
			goto no_memory;
		}
	}
#endif

	if ((in_flag & SLIM_BRVISIT_ADD_NOTIFY) != 0 && self->fNotifyProc != slim_nil) {
		err = (*self->fNotifyProc)(
			self, SLIM_BRVISIT_NOTIFY_ADD, pix, in_info, self->fNotifyAux);
		if (err != SLIM_E_OK) {
			goto no_memory;
		}
	}

	if (TSpecList_Length(list) > self->fClass->fMaxEntries) {
		/* too many entries, remove the oldest entry from hash and list */
		pix = TSpecList_Last(list);
		TBrowserVisit_RemovePix(self, pix);
	}

#ifdef SLIM_CONFIG_VISIT_DEBUG
	if (self->fClass->fNotifyProc != slim_nil) {
		(*self->fClass->fNotifyProc)(self);
	}
#endif

#ifdef ASE_SLIM_CONFIG_VISIT_SYNC
	if (self->fClass->fNotifySyncProc != slim_nil) {
		(*self->fClass->fNotifySyncProc)(self);

	}
#endif

	return SLIM_E_OK;

no_memory:
	if (url != slim_nil) {
		TURLString_Delete(url);
	}
	if (title != slim_nil) {
		TString_Delete(title);
	}
	if (pix != slim_pix_nil) {
		TSpecList_Remove(list, pix);
	}
	return err;
}

#define SLIM_BRVISIT_UPDATE_NOTIFY	0x00000001
#define SLIM_BRVISIT_UPDATE_LRU		0x00000002

static slim_int
TBrowserVisit_UpdateEntry(TBrowserVisit *self, TBrowserVisitInfo *in_info, slim_pix in_pix, slim_int in_flag)
{
	slim_int err;
	TSpecList *list;
	TString title, old_title;
	slim_int old_charset;
	TBrowserVisitEntry *entry;

	SLIM_ASSERT(in_pix != slim_pix_nil);

	err = SLIM_E_OK;
	list = &self->fList;

	if (in_info->fTitle != slim_nil) {
		title = String_NewTS(in_info->fTitle);
		if (title == slim_nil) {
			return SLIM_E_NOMEM;
		}
	} else {
		title = slim_nil;
	}

	entry = TSpecList_LocateItem(list, in_pix);
	/* save old title string in order to restore if fail */
	old_title = entry->fTitle;
	old_charset = entry->fCharSet;
	entry->fTitle = title;
	entry->fCharSet = in_info->fTitleCharSet;
	entry->fLastVisitTime = in_info->fVisitTime;
	TSpecList_UnlocateItem(list, in_pix);

#ifdef ASE_SLIM_CONFIG_VISIT_SYNC
	if ((in_flag & SLIM_BRVISIT_UPDATE_NOTIFY) != 0 && self->fNotifySyncProc != slim_nil) {
		/* Entry pointed by in_pix is removed if fail to update. */
		err = (*self->fNotifySyncProc)(self, SLIM_BRVISIT_NOTIFY_UPDATE, in_pix,
			in_info, self->fNotifyAux);
	}
#endif

	if ((in_flag & SLIM_BRVISIT_UPDATE_NOTIFY) != 0 && self->fNotifyProc != slim_nil) {
		/* Entry pointed by in_pix is removed if fail to update. */
		err = (*self->fNotifyProc)(self, SLIM_BRVISIT_NOTIFY_UPDATE, in_pix,
			in_info, self->fNotifyAux);
	}

	if (err == SLIM_E_OK) {
		if (old_title != slim_nil) {
			TString_Delete(old_title);
		}
		if ((in_flag & SLIM_BRVISIT_UPDATE_LRU) != 0) {
			TSpecList_Unchain(list, in_pix);
			TSpecList_ChainFirst(list, in_pix);
		}
	} else {
		/* restore old title string */
		entry = TSpecList_LocateItem(list, in_pix);
		if (entry->fTitle != slim_nil) {
			TString_Delete(entry->fTitle);
		}
		entry->fTitle = old_title;
		entry->fCharSet = old_charset;
		TSpecList_UnlocateItem(list, in_pix);
	}

#ifdef SLIM_CONFIG_VISIT_DEBUG
	if (self->fClass->fNotifyProc != slim_nil) {
		(*self->fClass->fNotifyProc)(self);
	}
#endif
	
#ifdef ASE_SLIM_CONFIG_VISIT_SYNC
	if (self->fClass->fNotifySyncProc != slim_nil) {
		(*self->fClass->fNotifySyncProc)(self);

	}
#endif

	return err;
}

static slim_int
TBrowserVisit_AppendEntry(TBrowserVisit *self, TURLString in_url, TString in_title, slim_int in_charset,
						  slim_time *in_visit_time, slim_bool in_root_doc)
{
	slim_int err;
	slim_pix pix;
	TBrowserVisitInfo info;

	if (self->fClass->fInhibit || self->fClass->fMaxEntries <= 0 ||
		TSpecList_Length(&self->fList) >= self->fClass->fMaxEntries) {
		return SLIM_E_OK;
	}

	TBrowserVisitInfo_Initialize(&info);
	info.fFlag = SLIM_BRVISIT_FLAG_BROWSER;
	if (in_root_doc) {
		info.fFlag |= SLIM_BRVISIT_FLAG_ROOT_DOC;
	}
	info.fURL = in_url;
	info.fTitle = in_title;
	info.fTitleCharSet = in_charset;
	info.fVisitTime = *in_visit_time;

	pix = TBrowserVisit_Find(self, in_url);
	if (pix == slim_pix_nil) {
		err = TBrowserVisit_AddEntry(self, &info,
			SLIM_BRVISIT_ADD_APPEND /* don't notidy */);
	} else {
		err = SLIM_E_OK;
	}
	TBrowserVisitInfo_Finalize(&info);

	return err;
}

slim_int
TBrowserVisit_Add(TBrowserVisit *self, TBrowserVisitInfo *in_info)
{
	slim_int err;
	slim_pix pix;

	SLIM_ASSERT(in_info != slim_nil);
	SLIM_ASSERT(in_info->fURL != slim_nil);

	if (self->fClass->fInhibit || self->fClass->fMaxEntries <= 0) {
		return SLIM_E_OK;
	}

	pix = TBrowserVisit_Find(self, in_info->fURL);
	if (pix == slim_pix_nil) {
		err = TBrowserVisit_AddEntry(self, in_info,
			SLIM_BRVISIT_ADD_NOTIFY /* prepend */);
	} else {
		err = TBrowserVisit_UpdateEntry(self, in_info, pix,
			SLIM_BRVISIT_UPDATE_NOTIFY|SLIM_BRVISIT_UPDATE_LRU);
	}

	return err;
}

slim_int
TBrowserVisit_SetTitle(TBrowserVisit *self, TURLString in_url, TString in_title, slim_int in_charset)
{
	slim_int result;
	slim_pix pix;
	TBrowserVisitInfo info;

	if (self->fClass->fMaxEntries <= 0) {
		return SLIM_E_OK;
	}

	pix = TBrowserVisit_Find(self, in_url);
	if (pix == slim_pix_nil) {
		return SLIM_E_NOTFOUND;
	}

	TBrowserVisitInfo_Initialize(&info);
	info.fFlag = SLIM_BRVISIT_FLAG_BROWSER;
	info.fURL = in_url;
	info.fTitle = in_title;
	info.fTitleCharSet = in_charset;
	slim_time_currenttime(&info.fVisitTime);

	result = TBrowserVisit_UpdateEntry(self, &info, pix, SLIM_FLAG_NONE);
	TBrowserVisitInfo_Finalize(&info);

	return result;
}

/* API */

void
BrowserVisit_Initialize(TBrowserVisitClass *in_class)
{
	SLIM_ENTER(BrowserVisit_Initialize);
	in_class->fMaxEntries = SLIM_CONFIG_VISIT_MAX_ENTRIES;
	in_class->fDaysToExpire = SLIM_CONFIG_VISIT_DAYS_TO_EXPIRE;
	in_class->fInhibit = slim_false;
#ifdef SLIM_CONFIG_VISIT_DEBUG
	in_class->fNotifyProc = slim_nil;
#endif
#ifdef ASE_SLIM_CONFIG_VISIT_SYNC
	in_class->fNotifySyncProc = slim_nil;
#endif

}

void
BrowserVisit_Finalize(TBrowserVisitClass *in_class)
{
	SLIM_ENTER(BrowserVisit_Finalize);
}

static slim_bool
TBrowserVisit_InitializeX(TBrowserVisit *self, TBrowserVisitClass *in_class, slim_int in_entry_size,
						  TBrowserVisit_NotifyProc in_notify_proc, slim_opaque in_aux,
						  TBrowserVisit_GetSerializableProc in_get_serializable_proc,
						  TBrowserVisit_GetDeserializableProc in_get_deserializable_proc)
{
	SLIM_ENTER(TBrowserVisit_Initialize);

	self->fClass = in_class;
	if (!TSpecList_Initialize(&self->fList, in_entry_size))
		return slim_false;
	THash_Initialize(&self->fHash, SLIM_CONFIG_VISIT_HASHSIZE, SLIM_OFFSETOF(TBrowserVisitEntry, fHashNext),
					 (slim_opaque)&self->fList, slim_nil, TBrowserVisitEntry_GetHashKey, TBrowserVisitEntry_ItemHash,
					 TBrowserVisitEntry_ExtHash, TBrowserVisitEntry_HashEqual, TBrowserVisitEntry_HashLock,
					 TBrowserVisitEntry_HashUnlock, &self->fHashTable[0]);
	self->fSerializationCtx = slim_nil;
	self->fNotifyProc = in_notify_proc;
#ifdef ASE_SLIM_CONFIG_VISIT_SYNC
	self->fNotifySyncProc = in_notify_proc;
#endif
	self->fNotifyAux = in_aux;
	self->fGetSerializableProc = in_get_serializable_proc;
	self->fGetDeserializableProc = in_get_deserializable_proc;
	return slim_true;
}

slim_bool
TBrowserVisit_Initialize(TBrowserVisit *self, TBrowserVisitClass *in_class)
{
	return TBrowserVisit_InitializeX(self, in_class, sizeof(TBrowserVisitEntry), slim_nil, (slim_opaque)0,
		TBrowserVisit_GetDefaultSerializable, TBrowserVisit_GetDefaultDeserializable);
}

void
TBrowserVisit_Finalize(TBrowserVisit *self)
{
	SLIM_ENTER(TBrowserVisit_Finalize);

	TBrowserVisit_MakeEmpty(self);
	TSpecList_Finalize(&self->fList);
	THash_Finalize(&self->fHash);

	SLIM_ASSERT(self->fSerializationCtx == slim_nil);
	if(self->fSerializationCtx){
		slim_memory_free((void *)self->fSerializationCtx);
	}
}

void
TBrowserVisit_MakeEmpty(TBrowserVisit *self)
{
	TSpecList *list = &self->fList;
	slim_pix pix, next;

	SLIM_ENTER(TBrowserVisit_MakeEmpty);

	pix = TSpecList_First(list);
	while (pix) {
		next = TSpecList_Next(list, pix);
		TBrowserVisit_RemovePix(self, pix);
		pix = next;
	}
	SLIM_ASSERT(TSpecList_Length(list) == 0);
	SLIM_ASSERT(TSpecList_Items(list) == 0);
}

slim_pix
TBrowserVisit_Find(TBrowserVisit *self, TURLString in_url)
{
	SLIM_ENTER(TBrowserVisit_Find);

	TBrowserVisit_Expire(self);
	return (slim_pix)THash_Find1(&self->fHash, (slim_opaque)in_url, slim_nil);
}

void
TBrowserVisit_Expire(TBrowserVisit *self)
{
	TSpecList *list = &self->fList;
	TBrowserVisitEntry *entry;
	slim_pix pix, prev;
	slim_bool expired;

	SLIM_ENTER(TBrowserVisit_Expire);

	if (self->fClass->fDaysToExpire < 0)
		return;	/* never expire */

	pix = TSpecList_Last(list);	/* the oldest entry */
	while (pix) {
		entry = TSpecList_LocateItem(list, pix);
		expired = TBrowserVisitEntry_IsExpired(self, &entry->fLastVisitTime);
		TSpecList_UnlocateItem(list, pix);
		if (!expired) {
			/* not expire this entry */
			break;	/* assume that the list is in order of last visit time */

		}
		prev = TSpecList_Prev(list, pix);
		TBrowserVisit_RemovePix(self, pix);
		pix = prev;
	}
}

void
TBrowserVisit_CutDown(TBrowserVisit *self)
{
	TSpecList *list = &self->fList;
	slim_pix pix, prev;

	SLIM_ENTER(TBrowserVisit_CutDown);

	if (TSpecList_Length(list) <= self->fClass->fMaxEntries)
		return;
	pix = TSpecList_Last(list);	/* the oldest entry */
	while (pix) {
		prev = TSpecList_Prev(list, pix);
		TBrowserVisit_RemovePix(self, pix);
		if (TSpecList_Length(list) <= self->fClass->fMaxEntries)
			break;
		pix = prev;
	}
}

void
TBrowserVisit_Remove(TBrowserVisit *self, slim_int in_n)
{
	TSpecList *list = &self->fList;
	slim_pix pix;

	SLIM_ENTER(TBrowserVisit_Remove);

	pix = TSpecList_Nth(list, in_n);
	TBrowserVisit_RemovePix(self, pix);
}

void
TBrowserVisit_RemovePix(TBrowserVisit *self, slim_pix in_pix)
{
	TSpecList *list = &self->fList;
	THash *hash = &self->fHash;
	TBrowserVisitEntry *entry;

	SLIM_ENTER(TBrowserVisit_RemovePix);

	if (!in_pix)
		return;

#ifdef ASE_SLIM_CONFIG_VISIT_SYNC
	if (self->fNotifySyncProc != slim_nil) {
		(*self->fNotifySyncProc)(self, SLIM_BRVISIT_NOTIFY_REMOVE, in_pix,
			slim_nil, self->fNotifyAux);
	}
#endif

	if (self->fNotifyProc != slim_nil) {
		(*self->fNotifyProc)(self, SLIM_BRVISIT_NOTIFY_REMOVE, in_pix,
			slim_nil, self->fNotifyAux);
	}

	THash_Remove1(hash, (slim_opaque)in_pix);
	entry = TSpecList_LocateItem(list, in_pix);
	TBrowserVisitEntry_Tidy(entry, slim_false);
	TSpecList_UnlocateItem(list, in_pix);
	TSpecList_Remove(list, in_pix);

#ifdef SLIM_CONFIG_VISIT_DEBUG
	if (self->fClass->fNotifyProc)
		(*self->fClass->fNotifyProc)(self);
#endif

/*// #ifdef ASE_SLIM_CONFIG_VISIT_SYNC
// 	if (self->fClass->fNotifySyncProc)
// 		(*self->fClass->fNotifySyncProc)(self);
// #endif	
*/
}

slim_int
TBrowserVisit_ExtendVisitEntry(TBrowserVisit *self, slim_int in_entry_size,
							   TBrowserVisit_NotifyProc in_proc, slim_opaque in_aux,
							   TBrowserVisit_GetSerializableProc in_get_serializable_proc,
							   TBrowserVisit_GetDeserializableProc in_get_deserializable_proc)
{
	slim_bool ok;
	TBrowserVisitClass *visit_class;

	if (in_entry_size < sizeof(TBrowserVisitEntry) ||
		in_get_serializable_proc == slim_nil ||
		in_get_deserializable_proc == slim_nil) {
		return SLIM_E_INVAL;
	}
	visit_class = self->fClass;
	TBrowserVisit_Finalize(self);	/* Entries already added are removed. */
	ok = TBrowserVisit_InitializeX(self, visit_class, in_entry_size, in_proc, in_aux,
		in_get_serializable_proc, in_get_deserializable_proc);
	return (ok ? SLIM_E_OK : SLIM_E_NOMEM);
}

/*
 * Iterator
 */

SLIM_API void
TBrowserVisit_GetIterator(TBrowserVisit *self, TObjectIterator *out_itr)
{
	TSpecList_InitIterator(&self->fList, out_itr);
}


/*
 * Serialize
 */

#define SLIM_BRVISIT_VERSION_MODULE	SLIM_T("BrowserVisit")
#define SLIM_BRVISIT_VERSION_MAJOR	(1)
#define SLIM_BRVISIT_VERSION_MINOR	(0)
#define SLIM_BRVISIT_VERSION_PATCH	(0)

static void
BrowserVisit_VersionInfo(TSerializable *in_self, TSerializeVersionInfo *out_info)
{
	out_info->fBase.fModule = SLIM_BRVISIT_VERSION_MODULE;
	out_info->fBase.fMajor = SLIM_BRVISIT_VERSION_MAJOR;
	out_info->fBase.fMinor = SLIM_BRVISIT_VERSION_MINOR;
	out_info->fBase.fPatch = SLIM_BRVISIT_VERSION_PATCH;
}

static void
BrowserVisit_CancelSerializableUnit(TSerializable *in_self, slim_opaque in_unit)
{
	TBrowserVisit *self = (TBrowserVisit *)in_self->fImplement;
	TObjectIterator *itr = (TObjectIterator *)in_unit;

	if(in_unit == slim_nil)
		return;

	TObjectIterator_Finalize(itr);
	slim_memory_free(itr);
	self->fSerializationCtx = slim_nil;
}

static slim_int
BrowserVisit_NextSerializableUnit(TSerializable *in_self, slim_opaque *inout_unit)
{
	TBrowserVisit *self = (TBrowserVisit *)in_self->fImplement;
	TObjectIterator *itr = (TObjectIterator *)*inout_unit;

	if(itr != slim_nil){
		if(TObjectIterator_Next(itr))
			return SLIM_E_OK;
		/* no more entries */
		BrowserVisit_CancelSerializableUnit(in_self, *inout_unit);
		*inout_unit = slim_nil;
		return SLIM_E_EOF;
	}

	/* first */
	if(self->fSerializationCtx != slim_nil){
		/* another serialization is running */
		return SLIM_E_GENERIC;
	}

	itr = slim_memory_alloc(sizeof(*itr));
	if(!itr)
		return SLIM_E_NOMEM;
	TBrowserVisit_GetIterator(self, itr);
	if(!TObjectIterator_First(itr)){
		/* no item */
		slim_memory_free(itr);
		*inout_unit = slim_nil;
		return SLIM_E_EOF;
	}
	self->fSerializationCtx = *inout_unit = (slim_opaque)itr;
	return SLIM_E_OK;
}

static slim_int
BrowserVisit_Serialize(TSerializable *in_self, slim_opaque in_unit, TSerializeOutput *in_output)
{
	TObjectIterator *itr = (TObjectIterator *)in_unit;
	slim_int err;
	TBrowserVisitEntry *entry;
	TString str;
	TURLString url;
	slim_time tm;

	entry = (TBrowserVisitEntry *)TObjectIterator_Lock(itr);

	TSerializeOutput_StartWrite(in_output);

	str = TBrowserVisitEntry_Title(entry);
	err = TSerializeOutput_WriteBool(in_output, (str != slim_nil));
	if(err == SLIM_E_OK && str){
		err = TSerializeOutput_WriteSS(in_output, TString_Lock(str), TString_Length(str), entry->fCharSet);
		TString_Unlock(str);
	}
	if(err != SLIM_E_OK)
		goto exit;

	url = TBrowserVisitEntry_URL(entry);
	err = TSerializeOutput_WriteBytes(in_output, TURLString_Lock(url), TURLString_Length(url));
	TURLString_Unlock(url);
	if(err != SLIM_E_OK)
		goto exit;

	TBrowserVisitEntry_LastVisitedTime(entry, &tm);
	err = TSerializeOutput_WriteInt(in_output, tm.day);
	if(err == SLIM_E_OK)
		err = TSerializeOutput_WriteInt(in_output, tm.msec);
	if(err == SLIM_E_OK)
		err = TSerializeOutput_WriteBool(in_output, TBrowserVisitEntry_IsRootDocument(entry));
	if(err != SLIM_E_OK)
		goto exit;

exit:
	TObjectIterator_Unlock(itr);
	switch(err){
	case SLIM_E_OK:
		TSerializeOutput_EndWrite(in_output);
		break;
	default:
		if(err != SLIM_E_NOMEM)
			err = SLIM_E_GENERIC;
		/* fall through */
	case SLIM_E_WOULDBLOCK:
	case SLIM_E_IOSLEEP:
		TSerializeOutput_CancelWrite(in_output);
		break;
	}

	return err;
}

void
TBrowserVisit_GetDefaultSerializable(TBrowserVisit *self, TSerializable *out_serializable)
{
	out_serializable->fImplement = (slim_opaque)self;
	out_serializable->fVersionInfo = BrowserVisit_VersionInfo;
	out_serializable->fNextUnit = BrowserVisit_NextSerializableUnit;
	out_serializable->fCancelUnit = BrowserVisit_CancelSerializableUnit;
	out_serializable->fSerialize = BrowserVisit_Serialize;
}

void
TBrowserVisit_GetSerializable(TBrowserVisit *self, TSerializable *out_serializable)
{
	(*self->fGetSerializableProc)(self, out_serializable);
}

/*
 * Deserialize
 */

static slim_bool
TBrowserVisit_IsSupportedVersion(TBrowserVisit *self, TVersionInfo *in_info)
{
	if(!slim_ss_streq_cs(SLIM_BRVISIT_VERSION_MODULE, slim_strlen(SLIM_BRVISIT_VERSION_MODULE), in_info->fModule))
		return slim_false;
	if(SLIM_BRVISIT_VERSION_MAJOR != in_info->fMajor)
		return slim_false;
	if(SLIM_BRVISIT_VERSION_MINOR < in_info->fMinor)
		return slim_false;
	SLIM_ASSERT(SLIM_BRVISIT_VERSION_PATCH >= in_info->fPatch);

	return slim_true;
}

enum {
	SLIM_BRVISIT_DSRLZ_ST_VERSION_CHECK = 1,
	SLIM_BRVISIT_DSRLZ_ST_DESERIALIZE,
	SLIM_BRVISIT_DSRLZ_STs
};

static slim_int
BrowserVisit_NewDeserializableUnit(TDeserializable *in_self, slim_opaque *inout_unit)
{
	TBrowserVisit *self = (TBrowserVisit *)in_self->fImplement;
	if(*inout_unit == slim_nil){
		/* first */
		if(self->fSerializationCtx != slim_nil){
			/* another serialization is running */
			return SLIM_E_GENERIC;
		}
		*inout_unit = (slim_opaque)1; /* dummy */
		self->fSerializationCtx = (slim_opaque)SLIM_BRVISIT_DSRLZ_ST_VERSION_CHECK;
	}
	return SLIM_E_OK;
}

static slim_int
BrowserVisit_Deserialize(TDeserializable *in_self, slim_opaque in_unit, TDeserializeInput *in_input)
{
	TBrowserVisit *self = (TBrowserVisit *)in_self->fImplement;
	slim_int err;
	slim_int title_chset;
	slim_bool is_rootdoc, has_title;
	TString title_str;
	TURLString url_str;
	slim_time tm;
	slim_split_ss title, url;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	title_chset = SLIM_BRVISIT_DSRLZ_ST_VERSION_CHECK;
#endif

	SLIM_INT_UNINITIALIZE(title_chset);
	SLIM_SPLIT_SS_UNINITIALIZE(title);

	if((slim_int)self->fSerializationCtx == SLIM_BRVISIT_DSRLZ_ST_VERSION_CHECK){
		TSerializeVersionInfo version;
		TDeserializeInput_VersionInfo(in_input, &version);
		if(!TBrowserVisit_IsSupportedVersion(self, &version.fBase))
			return SLIM_E_GENERIC;
		self->fSerializationCtx = (slim_opaque)SLIM_BRVISIT_DSRLZ_ST_DESERIALIZE;
	}

	TDeserializeInput_StartRead(in_input);

	err = TDeserializeInput_ReadBool(in_input, &has_title);
	if(err != SLIM_E_OK)
		goto exit;
	if(has_title){
		err = TDeserializeInput_ReadSS(in_input, &title.s, &title.len, &title_chset);
		if(err != SLIM_E_OK)
			goto exit;
	}
	err = TDeserializeInput_ReadBytes(in_input, &url.s, &url.len);
	if(err != SLIM_E_OK)
		goto exit;
	err = TDeserializeInput_ReadInt(in_input, &tm.day);
	if(err != SLIM_E_OK)
		goto exit;
	err = TDeserializeInput_ReadInt(in_input, &tm.msec);
	if(err != SLIM_E_OK)
		goto exit;
	err = TDeserializeInput_ReadBool(in_input, &is_rootdoc);
	if(err != SLIM_E_OK)
		goto exit;

	if(!has_title){
		title_str = slim_nil;
	}else{
		title_str = String_NewArchCharsetSS(title.s, title.len, title_chset, &title_chset);
		if(!title_str){
			err = SLIM_E_NOMEM;
			goto exit;
		}
	}

	url_str = URLString_NewSS(url.s, url.len);
	if(!url_str){
		if(title_str)
			TString_Delete(title_str);
		err = SLIM_E_NOMEM;
		goto exit;
	}

	if (!TBrowserVisitEntry_IsExpired(self, &tm)) {
		TBrowserVisit_AppendEntry(self, url_str, title_str, title_chset, &tm, is_rootdoc);
	}
	TURLString_Delete(url_str);
	if(title_str)
		TString_Delete(title_str);
exit:
	switch(err){
	case SLIM_E_OK:
		TDeserializeInput_EndRead(in_input);
		break;
	default:
		if(err != SLIM_E_NOMEM)
			err = SLIM_E_GENERIC;
		/* fall through */
	case SLIM_E_WOULDBLOCK:
	case SLIM_E_IOSLEEP:
		TDeserializeInput_CancelRead(in_input);
		break;
	}
	return err;
}

static void
BrowserVisit_EndCancelDeserialize(TDeserializable *in_self, slim_opaque in_unit, slim_int in_which)
{
	TBrowserVisit *self = (TBrowserVisit *)in_self->fImplement;
	self->fSerializationCtx = slim_nil;
}

void
TBrowserVisit_GetDefaultDeserializable(TBrowserVisit *self, TDeserializable *out_deserializable)
{
	out_deserializable->fImplement = (slim_opaque)self;
	out_deserializable->fNewUnit = BrowserVisit_NewDeserializableUnit;
	out_deserializable->fDeserialize = BrowserVisit_Deserialize;
	out_deserializable->fEndCancel = BrowserVisit_EndCancelDeserialize;
}

void
TBrowserVisit_GetDeserializable(TBrowserVisit *self, TDeserializable *out_deserializable)
{
	(*self->fGetDeserializableProc)(self, out_deserializable);
}

slim_int
TBrowserVisit_ObsoleteDeserialize(TBrowserVisit *self, slim_byte *in_buf, slim_int in_len)
{
	slim_int url_len, title_len;
	slim_char *p = in_buf;
	slim_char *q = in_buf;
	TURLString url;
	TString title;
	slim_int charset;
	slim_time visit_time;
	slim_bool root;

	while (in_len >= 4 * 6)  {
		url_len = SLIM_PEEK_32_LE_UA(p);
		in_len -= url_len;
		if (url_len < 0 || in_len < 0)
			break;
		p += 4;

		title_len = SLIM_PEEK_32_LE_UA(p);
		if (title_len >= 0)
			in_len -= title_len;
		if (title_len < -1 || in_len < 0)
			break;
		p += 4;

		in_len -= 4 * 6;
		if (in_len < 0)
			break;

		url = URLString_NewSS(p, url_len);
		if (!url)
			break;
		p += url_len;

		if (title_len >= 0) {
			title = String_NewSS(p, title_len);
			if (!title) {
				TURLString_Delete(url);
				break;
			}
			p += title_len;
		} else {
			title = slim_nil;
		}

		charset = SLIM_PEEK_32_LE_UA(p);
		p += 4;

		visit_time.day = SLIM_PEEK_32_LE_UA(p);
		p += 4;
		visit_time.msec = SLIM_PEEK_32_LE_UA(p);
		p += 4;
		root = (SLIM_PEEK_32_LE_UA(p) != 0);
		p += 4;

		if (!TBrowserVisitEntry_IsExpired(self, &visit_time)) {
			TBrowserVisit_AppendEntry(self, url, title, charset, &visit_time, root);
		}

		if (title)
			TString_Delete(title);
		TURLString_Delete(url);
		q = p;
	}
	return (q - in_buf);
}

#ifdef SLIM_CONFIG_VISIT_DEBUG
void
BrowserVisit_SetDebugProc(TBrowserVisitClass *in_class, void (*in_notify_proc)(TBrowserVisit *in_visit))
{
	in_class->fNotifyProc = in_notify_proc;
}
#endif

#ifdef ASE_SLIM_CONFIG_VISIT_SYNC
void
BrowserVisit_SetSyncProc(TBrowserVisitClass *in_class, void (*in_notify_proc)(TBrowserVisit *in_visit))
{
	in_class->fNotifySyncProc = in_notify_proc;
}
#endif

