/*
	nf_widget_preference.c
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_WIDGET
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
#include <slim/private/widget/bondisecuritymgr/bondisecuritymgr.h>
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

/*
 * Structure of Serialized Data
 *
 * ------------------------------------------------------------------------------------------------------
 * | key1_len (4 byte) | val1_len (4 byte) | key1 (key1_len byte) | val1 (val1_len byte) | key2_len | ...
 * ------------------------------------------------------------------------------------------------------
 *
 * Serialized data doesn't has checksum value.
 */

/* #define SLIM_CONFIG_WIDGET_DEBUG_PREF */
#ifdef SLIM_CONFIG_WIDGET_DEBUG_PREF
#define SLIM_WIDGET_PREF_DP(arg)	SLIM_DP(arg)
#else
#define SLIM_WIDGET_PREF_DP(arg)	((void)0)
#endif

#define SLIM_WIDGET_PREF_32BIT_DATA_SIZE				(4)	/* byte */
#define SLIM_WIDGET_PREF_HASH_TABLE_SIZE				(1024)

#define SLIM_CONFIG_WIDGET_STATISTICS_OBSOLETE_PREFERENCE_SEPARATOR 0xFF
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
#define SLIM_CONFIG_WIDGET_BONDI_STORAGE_PREFERENCE_SEPARATOR BONDI_PREF_PROMPTSTORAGE_PREFERENCE_SEPARATOR
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

#define SLIM_WIDGET_PREF_ENTRY_PSUEDOREMOVED_FLAG 0xFDFDFDFD

struct TWidgetPrefItem_ {
	slim_opaque fHashNext;
	slim_char *fKey;
	slim_int fKeyLen;
	slim_char *fValue;
	slim_int fValueLen;
	slim_int fPreferenceType;
};
typedef struct TWidgetPrefItem_ TWidgetPrefItem;

enum {
	SLIM_WIDGET_PREF_COOKIE_STATE_KEYLEN1 = 0,
	SLIM_WIDGET_PREF_COOKIE_STATE_KEYLEN2,
	SLIM_WIDGET_PREF_COOKIE_STATE_KEYLEN3,
	SLIM_WIDGET_PREF_COOKIE_STATE_KEYLEN4,
	SLIM_WIDGET_PREF_COOKIE_STATE_VALUELEN1,
	SLIM_WIDGET_PREF_COOKIE_STATE_VALUELEN2,
	SLIM_WIDGET_PREF_COOKIE_STATE_VALUELEN3,
	SLIM_WIDGET_PREF_COOKIE_STATE_VALUELEN4,
	SLIM_WIDGET_PREF_COOKIE_STATE_KEY,
	SLIM_WIDGET_PREF_COOKIE_STATE_VALUE,
	SLIM_WIDGET_PREF_COOKIE_STATE_IN_OBSOLETE_PREFERENCE,
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	SLIM_WIDGET_PREF_COOKIE_STATE_BONDI_PROMPTSTORAGE,
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	SLIM_WIDGET_PREF_COOKIE_STATES
};

struct iTWidgetPref_ {
	TWidgetContent fWidgetContent;
	slim_bool fDirty;
	slim_bool fNeedGarbageSweep;
	slim_int fTotalSize;
	slim_int fMaxSize;
	slim_opaque fContentID;
	TSpecList fList;
	THash fHash;
	slim_opaque fHashTable[SLIM_WIDGET_PREF_HASH_TABLE_SIZE];
};
typedef struct iTWidgetPref_ iTWidgetPref;

#define TWidgetPref_Lock(self)		((iTWidgetPref *)slim_handle_lock((slim_handle)(self)))
#define TWidgetPref_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TWidgetPref_Locate(self)	((iTWidgetPref *)slim_handle_locate((slim_handle)(self)))
#define TWidgetPref_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

static slim_int
TWidgetPrefItem_Initialize(TWidgetPrefItem *self, slim_char *in_key, slim_int in_key_len,
	slim_char *in_val, slim_int in_val_len)
{
	slim_memset(self, 0, sizeof(TWidgetPrefItem));

	self->fKey = slim_memory_alloc(in_key_len + 1);
	if (self->fKey == slim_nil) {
		return SLIM_E_NOMEM;
	}
	slim_memset(self->fKey, 0, in_key_len + 1);
	slim_memcpy(self->fKey, in_key, in_key_len);
	self->fKeyLen = in_key_len;

	self->fValue = slim_memory_alloc(in_val_len + 1);
	if (self->fValue == slim_nil) {
		slim_memory_free(self->fKey);
		return SLIM_E_NOMEM;
	}
	slim_memset(self->fValue, 0, in_val_len + 1);
	slim_memcpy(self->fValue, in_val, in_val_len);
	self->fValueLen = in_val_len;

	self->fPreferenceType = SLIM_WIDGET_PREF_TYPE_UNSPECIFIED;
	SLIM_WIDGET_PREF_DP(("[PrefCacheLib] INFO: New Item is created. KEY=[%s] Val=[%s]",
		self->fKey, self->fValue));

	return SLIM_E_OK;
}

static void
TWidgetPrefItem_Finalize(TWidgetPrefItem *self)
{
	SLIM_WIDGET_PREF_DP(("[PrefCacheLib] INFO: Cache Entry is deleted. Key=[%s] Val=[%s]",
		self->fKey, self->fValue));

	if (self->fKey) {
		slim_memory_free(self->fKey);
		self->fKey = slim_nil;
		self->fKeyLen = 0;
	}
	if (self->fValue) {
		slim_memory_free(self->fValue);
		self->fValue = slim_nil;
		self->fValueLen = 0;
	}
}

static slim_int
TWidgetPrefItem_SetValue(TWidgetPrefItem *self, slim_char *in_val, slim_int in_val_len)
{
	slim_char *buf;

	buf = slim_memory_realloc(self->fValue, in_val_len + 1);
	if (buf == slim_nil) {
		return SLIM_E_NOMEM;
	}

	self->fValue = buf;
	slim_memset(self->fValue, 0, in_val_len + 1);
	slim_memcpy(self->fValue, in_val, in_val_len);
	self->fValueLen = in_val_len;

	SLIM_WIDGET_PREF_DP(("[PrefCacheLib] INFO: Item (Key=[%s]) Value is changed to [%s]",
		self->fKey, self->fValue));

	return SLIM_E_OK;
}

static slim_int
TWidgetPrefItem_SerializedSize(TWidgetPrefItem *self)
{
	slim_int ret;

	ret = 4 /* KeyLen Area */ + 4 /* ValueLen Area */  + self->fKeyLen /* Key Area */+ self->fValueLen; /* Value Area */
	return ret;
}

static slim_opaque
WidgetPref_HashGetKey(void *in_located_item)
{
	TWidgetPrefItem *entry;
	entry = (TWidgetPrefItem *)in_located_item;

	return (slim_opaque)entry;
}


static slim_int
WidgtPref_HashItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	TWidgetPrefItem *item;
	slim_int hash;

	item = (TWidgetPrefItem *)in_item_key;
	hash = slim_ss_hash(item->fKey, item->fKeyLen);
	return hash;
}

static slim_int
WidgetPref_HashExtHash(slim_opaque in_ext_key)
{
	TWidgetPrefItem *item;
	slim_int hash;

	item = (TWidgetPrefItem *)in_ext_key;
	hash = slim_ss_hash(item->fKey, item->fKeyLen);
	return hash;
}

static slim_bool
WidgetPref_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, slim_int in_full_hash)
{
	TWidgetPrefItem *entry_item;
	TWidgetPrefItem *key_item;
	slim_bool ret;

	entry_item = (TWidgetPrefItem *)in_item_key;
	key_item = (TWidgetPrefItem *)in_ext_key;

	ret = slim_ss_streq_ss(entry_item->fKey, entry_item->fKeyLen, key_item->fKey, key_item->fKeyLen);
	return ret;
}

static void *
WidgetPref_HashLockItem(slim_opaque in_item_coll, slim_opaque in_item)
{
	void *p;
	TWidgetPref pref;
	iTWidgetPref *ipref;

	pref = (TWidgetPref)in_item_coll;
	ipref = TWidgetPref_Lock(pref);
	p = TSpecList_LockItem(&ipref->fList, (slim_pix)in_item);
	TWidgetPref_Unlock(pref);

	return p;
}


static void
WidgetPref_HashUnlockItem(slim_opaque in_item_coll, slim_opaque in_item)
{
	TWidgetPref pref;
	iTWidgetPref *ipref;

	pref = (TWidgetPref)in_item_coll;
	ipref = TWidgetPref_Lock(pref);
	TSpecList_UnlockItem(&ipref->fList, (slim_pix)in_item);
	TWidgetPref_Unlock(pref);
}

TWidgetPref
WidgetPref_New(TWidgetContent in_widget_content, slim_opaque in_content_id, slim_int in_max_size)
{
	TWidgetPref self;
	iTWidgetPref *iself;
	slim_bool ret;

	self = (TWidgetPref)slim_handle_alloc((sizeof(iTWidgetPref)));
	if (self == slim_nil) {
		return slim_nil;
	}

	iself = TWidgetPref_Lock(self);
	slim_memset(iself, 0, sizeof(iTWidgetPref));

	iself->fWidgetContent = in_widget_content;

	ret = TSpecList_Initialize(&iself->fList, sizeof(TWidgetPrefItem));
	if (!ret) {
		TWidgetPref_Unlock(self);
		slim_handle_free((slim_handle)self);
		return slim_nil;
	}

	THash_Initialize(&iself->fHash, SLIM_WIDGET_PREF_HASH_TABLE_SIZE,
		SLIM_OFFSETOF(TWidgetPrefItem, fHashNext), (slim_opaque)self, slim_nil,
		WidgetPref_HashGetKey, WidgtPref_HashItemHash, WidgetPref_HashExtHash,
		WidgetPref_HashEqual, WidgetPref_HashLockItem, WidgetPref_HashUnlockItem,
		&iself->fHashTable[0]);

	iself->fContentID = in_content_id;
	iself->fDirty = slim_false;
	iself->fNeedGarbageSweep = slim_false;
	iself->fTotalSize = 0;
	iself->fMaxSize = in_max_size;

	TWidgetPref_Unlock(self);
	return self;
}

void
TWidgetPref_Delete(TWidgetPref self)
{
	iTWidgetPref *iself;
	TWidgetPrefItem *entry;
	TListVisit visit;
	slim_bool ret_visit;

	iself = TWidgetPref_Lock(self);

	ret_visit = TSpecList_BeginVisit(&iself->fList, slim_pix_nil, &visit);
	if (ret_visit) {
		entry = TSpecList_VisitFirst(&iself->fList, &visit);
		while (entry){
			TWidgetPrefItem_Finalize(entry);
			entry = TSpecList_VisitNext(&iself->fList, &visit);
		}
	}
	TSpecList_EndVisit(&iself->fList, &visit);

	TSpecList_Finalize(&iself->fList);
	THash_Finalize(&iself->fHash);
	TWidgetPref_Unlock(self);
	slim_handle_free((slim_handle)self);
}

void
TWidgetPref_SetDirty(TWidgetPref self, slim_bool in_dirty)
{
	iTWidgetPref *iself;

	iself = TWidgetPref_Locate(self);
	iself->fDirty = in_dirty;
	TWidgetPref_Unlocate(self);
}

static slim_int
iTWidgetPref_CreateEntry(iTWidgetPref *iself, slim_int in_hash, slim_int in_preference_type,
						 slim_char *in_key, slim_int in_key_len, slim_char *in_value, slim_int in_value_len)
{
	TWidgetPrefItem *entry;
	TWidgetPrefItem new_entry;
	slim_int ret, size_diff;
	slim_pix pix;
	slim_int max_size;

	size_diff = 0;
	max_size = iself->fMaxSize;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	max_size -= SLIM_CONFIG_BONDI_PREF_SIZE;
#endif

	/* Create new entry */
	ret = TWidgetPrefItem_Initialize(&new_entry, in_key, in_key_len, in_value, in_value_len);
	if (ret != SLIM_E_OK) {
		return SLIM_E_NOMEM;
	}
	SLIM_ASSERT(in_preference_type != SLIM_WIDGET_PREF_TYPE_W3C_MODIFIED);
	new_entry.fPreferenceType = in_preference_type;
	if (new_entry.fPreferenceType != SLIM_WIDGET_PREF_TYPE_W3C) {
		size_diff =  TWidgetPrefItem_SerializedSize(&new_entry);
		if (iself->fTotalSize + size_diff > max_size) {
			SLIM_DP(("[PrefCacheLib] ERROR: Total Cache Size is over. Total Size=[%d]", iself->fTotalSize));
			TWidgetPrefItem_Finalize(&new_entry);
			return SLIM_E_NOMEM;
		}
	}
	pix = TSpecList_Append(&iself->fList, &new_entry);
	if (!pix) {
		TWidgetPrefItem_Finalize(&new_entry);
		return SLIM_E_NOMEM;
	}
	entry = TSpecList_LocateItem(&iself->fList, pix);
	THash_Insert1(&iself->fHash, (slim_opaque)pix, entry, in_hash);
	TSpecList_UnlocateItem(&iself->fList, pix);
	if (new_entry.fPreferenceType == SLIM_WIDGET_PREF_TYPE_W3C) {
		size_diff = 0;
	}
	iself->fTotalSize += size_diff;
	SLIM_WIDGET_PREF_DP(("[PrefCacheLib] INFO: Cache(ID=[%d]): New Cache Entry is added. Total Cache Size = [%d]",
		iself->fContentID, iself->fTotalSize));

	return SLIM_E_OK;
}

static slim_int
iTWidgetPref_UpdateEntry(iTWidgetPref *iself, slim_pix in_pix, slim_int in_preference_type,
						 slim_char *in_value, slim_int in_value_len)
{
	TWidgetPrefItem *entry;
	slim_int ret, size_diff;
	slim_int max_size;

	max_size = iself->fMaxSize;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	max_size -= SLIM_CONFIG_BONDI_PREF_SIZE;
#endif

	/* Already [in_key]'s Entry is added. */
	entry = TSpecList_LockItem(&iself->fList, in_pix);
	if (entry->fPreferenceType == SLIM_WIDGET_PREF_TYPE_W3C) {
		size_diff = TWidgetPrefItem_SerializedSize(entry) + in_value_len - entry->fValueLen;
	} else if (entry->fPreferenceType == SLIM_WIDGET_PREF_TYPE_W3C_PSUEDOREMOVED) {
		SLIM_ASSERT(in_preference_type == SLIM_WIDGET_PREF_TYPE_UNSPECIFIED);
		size_diff = in_value_len;
	} else {
		SLIM_ASSERT(in_preference_type == SLIM_WIDGET_PREF_TYPE_UNSPECIFIED);
		size_diff = in_value_len - entry->fValueLen;
	}
	if (iself->fTotalSize + size_diff > max_size) {
		SLIM_DP(("[PrefCacheLib] ERROR: Total Cache Size is over. Total Size=[%d]", iself->fTotalSize));
		TSpecList_UnlockItem(&iself->fList, in_pix);
		return SLIM_E_NOMEM;
	}
	ret = TWidgetPrefItem_SetValue(entry, in_value, in_value_len);
	if (ret == SLIM_E_OK) {
		if (in_preference_type == SLIM_WIDGET_PREF_TYPE_W3C_PSUEDOREMOVED) {
			/* from deserialization */
			SLIM_ASSERT(entry->fPreferenceType == SLIM_WIDGET_PREF_TYPE_W3C);
			entry->fPreferenceType = SLIM_WIDGET_PREF_TYPE_W3C_PSUEDOREMOVED;
		} else if (entry->fPreferenceType != SLIM_WIDGET_PREF_TYPE_UNSPECIFIED) {
			entry->fPreferenceType = SLIM_WIDGET_PREF_TYPE_W3C_MODIFIED;
		}
	}
	TSpecList_UnlockItem(&iself->fList, in_pix);
	if (ret != SLIM_E_OK) {
		return SLIM_E_NOMEM;
	}
	iself->fTotalSize += size_diff;
	SLIM_WIDGET_PREF_DP(("[PrefCacheLib] INFO: Total Cache Size is changed. Size= [%d]", iself->fTotalSize));

	return SLIM_E_OK;
}

slim_int
TWidgetPref_Set(TWidgetPref self, slim_char *in_key, slim_int in_key_len, slim_char *in_value, slim_int in_value_len,
				slim_int in_preference_type)
{
	iTWidgetPref *iself;
	slim_pix pix;
	TWidgetPrefItem key_entry;
	slim_int hash;
	slim_int ret;
	slim_int max_size;

	SLIM_ASSERT(in_key != slim_nil);
	SLIM_ASSERT(in_key_len > 0);
	SLIM_ASSERT(in_value != slim_nil);
	SLIM_ASSERT(in_value_len >= 0);

	iself = TWidgetPref_Lock(self);

	max_size = iself->fMaxSize;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	max_size -= SLIM_CONFIG_BONDI_PREF_SIZE;
#endif

	SLIM_ASSERT(in_preference_type != SLIM_WIDGET_PREF_TYPE_W3C_MODIFIED);
	key_entry.fKey = in_key;
	key_entry.fKeyLen = in_key_len;
	pix = (slim_pix)THash_Find1(&iself->fHash, (slim_opaque)&key_entry, &hash);
	if (pix) {
		if (in_preference_type == SLIM_WIDGET_PREF_TYPE_W3C) {
			/* NFW Spec: give priority to first appearance in config.xml */
			TWidgetPref_Unlock(self);
			return SLIM_E_OK;
		}
		ret = iTWidgetPref_UpdateEntry(iself, pix, in_preference_type, in_value, in_value_len);
	} else {
		if (in_preference_type == SLIM_WIDGET_PREF_TYPE_W3C_PSUEDOREMOVED) {
			/* This content might be updated, so unnecessary data must be passed. */
			iself->fNeedGarbageSweep = slim_true;
			TWidgetPref_Unlock(self);
			return SLIM_E_OK;
		}
		ret = iTWidgetPref_CreateEntry(iself, hash, in_preference_type, in_key, in_key_len,
										in_value, in_value_len);
	}

	if (ret == SLIM_E_OK) {
		iself->fDirty = slim_true;
	}
	TWidgetPref_Unlock(self);
	return ret;
}

slim_int
TWidgetPref_Get(TWidgetPref self, slim_char *in_key, slim_int in_key_len, slim_char **out_val, slim_int *out_val_len)
{
	iTWidgetPref *iself;
	slim_pix pix;
	TWidgetPrefItem *entry;
	TWidgetPrefItem key_entry;
	slim_int ret;

	SLIM_ASSERT(in_key != slim_nil);
	SLIM_ASSERT(in_key_len > 0);
	SLIM_ASSERT(out_val != slim_nil);
	SLIM_ASSERT(out_val_len != slim_nil);

	iself = TWidgetPref_Lock(self);

	key_entry.fKey = in_key;
	key_entry.fKeyLen = in_key_len;
	pix = (slim_pix)THash_Find1(&iself->fHash, (slim_opaque)&key_entry, slim_nil);
	if (pix == slim_nil) {
		ret = SLIM_E_NOTFOUND;
		goto error_exit;
	}
	entry = TSpecList_LockItem(&iself->fList, pix);
	if (entry->fPreferenceType == SLIM_WIDGET_PREF_TYPE_W3C_PSUEDOREMOVED) {
		TSpecList_UnlockItem(&iself->fList, pix);
		ret = SLIM_E_NOTFOUND;
		goto error_exit;
	}
	if (out_val) {
		*out_val = entry->fValue; /* it does not copy */
	}
	if (out_val_len) {
		*out_val_len = entry->fValueLen;
	}
	TSpecList_UnlockItem(&iself->fList, pix);
	TWidgetPref_Unlock(self);

	return SLIM_E_OK;

error_exit:
	TWidgetPref_Unlock(self);
	if (out_val) {
		*out_val = slim_nil;
	}
	if (out_val_len) {
		*out_val_len = 0;
	}
	return ret;
}

slim_int
TWidgetPref_Remove(TWidgetPref self, slim_char *in_key, slim_int in_len)
{
	iTWidgetPref *iself;
	slim_pix pix;
	TWidgetPrefItem *entry;
	TWidgetPrefItem key_entry;
	slim_int size;
	slim_bool ret;
	slim_int size_diff;

	SLIM_ASSERT(in_key != slim_nil);
	SLIM_ASSERT(in_len > 0);

	iself = TWidgetPref_Lock(self);

	key_entry.fKey = in_key;
	key_entry.fKeyLen = in_len;
	pix = (slim_pix)THash_Find1(&iself->fHash, (slim_opaque)&key_entry, slim_nil);
	if (!pix) {
		TWidgetPref_Unlock(self);
		return SLIM_E_NOTFOUND;
	}
	entry = TSpecList_LockItem(&iself->fList, pix);
	switch (entry->fPreferenceType) {
	case SLIM_WIDGET_PREF_TYPE_W3C_PSUEDOREMOVED:
		TSpecList_UnlockItem(&iself->fList, pix);
		TWidgetPref_Unlock(self);
		return SLIM_E_NOTFOUND;
	case SLIM_WIDGET_PREF_TYPE_W3C:
	case SLIM_WIDGET_PREF_TYPE_W3C_MODIFIED:
		SLIM_ASSERT(0 <= entry->fValueLen);
		size_diff = entry->fValueLen;
		ret = TWidgetPrefItem_SetValue(entry, SLIM_T(""), 0);
		if (ret == SLIM_E_OK) {
			if (entry->fPreferenceType == SLIM_WIDGET_PREF_TYPE_W3C) {
				iself->fTotalSize += TWidgetPrefItem_SerializedSize(entry);
			} else { /* SLIM_WIDGET_PREF_TYPE_W3C_MODIFIED */
				SLIM_ASSERT(size_diff < iself->fTotalSize);
				iself->fTotalSize -= size_diff;
			}
			entry->fPreferenceType = SLIM_WIDGET_PREF_TYPE_W3C_PSUEDOREMOVED;
			iself->fDirty = slim_true;
		}
		TSpecList_UnlockItem(&iself->fList, pix);
		TWidgetPref_Unlock(self);
		return ret;
	case SLIM_WIDGET_PREF_TYPE_UNSPECIFIED:
	default:
		break;
	}
	TSpecList_UnlockItem(&iself->fList, pix);
	ret = THash_Remove1(&iself->fHash, (slim_opaque)pix);
	if (!ret) {
		TWidgetPref_Unlock(self);
		return SLIM_E_GENERIC;
	}

	entry = TSpecList_LockItem(&iself->fList, pix);
	size = TWidgetPrefItem_SerializedSize(entry);
	TWidgetPrefItem_Finalize(entry);
	TSpecList_UnlockItem(&iself->fList, pix);

	TSpecList_Remove(&iself->fList, pix);

	iself->fTotalSize -= size;
	iself->fDirty = slim_true;
	SLIM_WIDGET_PREF_DP(("[PrefCacheLib] INFO: Cache(ID=[%d]): Cache Entry is removed. Total Cache Size = [%d]",
		iself->fContentID, iself->fTotalSize));
	TWidgetPref_Unlock(self);

	return SLIM_E_OK;
}

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
static slim_bool
TWidgetPref_IsBONDIPromptStorageChanged(TWidgetPref self)
{
	slim_bool changed;
	iTWidgetPref *iself;
	slim_int result;
	slim_opaque security_execution;

	iself = TWidgetPref_Lock(self);
	security_execution = TWidgetContent_SecurityExecution(iself->fWidgetContent);
	result = TBONDISecurityExecution_IsPromptStorageChanged((TBONDISecurityExecution)security_execution, &changed);
	if (result != SLIM_E_OK) {
		changed = slim_false;
	}
	TWidgetPref_Unlock(self);

	return changed;
}

static slim_int
TWidgetPref_GetBONDIPromptStorageSize(TWidgetPref self, slim_int *out_size)
{
	iTWidgetPref *iself;
	slim_int result, bondi_storage_size;
	slim_opaque security_execution;

	iself = TWidgetPref_Locate(self);
	security_execution = TWidgetContent_SecurityExecution(iself->fWidgetContent);
	TWidgetPref_Unlocate(self);
	result = TBONDISecurityExecution_SerializedPromptStorageSize((TBONDISecurityExecution)security_execution, &bondi_storage_size);
	if (result != SLIM_E_OK) {
		*out_size = 0;
		return result;
	}
	SLIM_ASSERT(0 <= bondi_storage_size);
	*out_size = bondi_storage_size;

	return result;
}

static slim_int
TWidgetPref_BONDISerializedSize(TWidgetPref self)
{
	slim_int result;
	slim_int bondi_storage_size;

	bondi_storage_size = 0;

	result = TWidgetPref_GetBONDIPromptStorageSize(self, &bondi_storage_size);
	if (result != SLIM_E_OK) {
		return -1;
	}

	if (bondi_storage_size > 0) {
		bondi_storage_size += 1 /* SLIM_CONFIG_WIDGET_BONDI_STORAGE_PREFERENCE_SEPARATOR */ +
				SLIM_WIDGET_PREF_32BIT_DATA_SIZE /* Storage Size */;
	}

	return bondi_storage_size;
}

static slim_int
TWidgetPref_BONDISerializePromptStorage(TWidgetPref self, TWidgetPrefCookie *inout_cookie, slim_char *out_buf, slim_int in_len, slim_int *out_len)
{
	iTWidgetPref *iself;
	slim_int result, write_len, size_bondi;
	slim_opaque security_execution;

	SLIM_ASSERT(self);

	size_bondi = TWidgetPref_BONDISerializedSize(self);
	if (size_bondi <= 0) {
		return SLIM_E_OK;
	}

	iself = TWidgetPref_Locate(self);
	security_execution = TWidgetContent_SecurityExecution(iself->fWidgetContent);
	TWidgetPref_Unlocate(self);

	result = TBONDISecurityExecution_SerializePromptStorage((TBONDISecurityExecution)security_execution, &inout_cookie->fBONDIPromptCookie, out_buf, in_len, &write_len);
	return result;
}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

slim_bool
TWidgetPref_IsChanged(TWidgetPref self)
{
	slim_bool changed;
	iTWidgetPref *iself;

	iself = TWidgetPref_Locate(self);
	changed = iself->fDirty;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	changed |= TWidgetPref_IsBONDIPromptStorageChanged(self);
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	changed = changed || iself->fNeedGarbageSweep;
	TWidgetPref_Unlocate(self);

	return changed;
}

slim_int
TWidgetPref_SerializedSize(TWidgetPref self)
{
	slim_int size;
	iTWidgetPref *iself;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_int size_bondi;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	iself = TWidgetPref_Locate(self);
	size = iself->fTotalSize;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	if (size < 0) {
		goto exit;
	}
	size_bondi = TWidgetPref_BONDISerializedSize(self);
	if (size_bondi < 0) {
		goto exit;
	}
	if (size + size_bondi <= iself->fMaxSize) {
		size += size_bondi;
	}
exit:
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	TWidgetPref_Unlocate(self);

	return size;
}

static void
TWidgetPrefCookie_Initialize(TWidgetPrefCookie *self, slim_int in_type)
{
	self->fType = in_type;
	self->fState = SLIM_WIDGET_PREF_COOKIE_STATE_KEYLEN1;
	self->fRemain = 0;
	self->fTotal = 0;
	self->fKeyLen = 0;
	self->fValueLen = 0;
	self->fKey = slim_nil;
	self->fValue = slim_nil;
	self->fSerializePix = slim_pix_nil;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	switch (in_type) {
	case SLIM_WIDGET_PREF_COOKIE_TYPE_LOAD:
		TBONDIPromptStorageCookie_Initialize(&self->fBONDIPromptCookie, SLIM_BONDI_PROMPTSTORAGE_COOKIE_TYPE_LOAD);
		break;
	case SLIM_WIDGET_PREF_COOKIE_TYPE_SAVE:
		TBONDIPromptStorageCookie_Initialize(&self->fBONDIPromptCookie, SLIM_BONDI_PROMPTSTORAGE_COOKIE_TYPE_SAVE);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	self->fPreferenceType = SLIM_WIDGET_PREF_TYPE_UNSPECIFIED;
}

static void
TWidgetPrefCookie_Finalize(TWidgetPrefCookie *self)
{
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	TBONDIPromptStorageCookie_Finalize(&self->fBONDIPromptCookie);
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	if (self->fKey != slim_nil) {
		slim_memory_free(self->fKey);
	}
	if (self->fValue != slim_nil) {
		slim_memory_free(self->fValue);
	}
}

static slim_bool
TWidgetPref_NeedlessToSerialize(TWidgetPref self, slim_pix in_pix)
{
	iTWidgetPref *iself;
	TWidgetPrefItem *entry;
	slim_bool needless;

	needless = slim_false;
	iself = TWidgetPref_Locate(self);
	entry = TSpecList_LocateItem(&iself->fList, in_pix);
	if (entry->fPreferenceType == SLIM_WIDGET_PREF_TYPE_W3C) {
		needless = slim_true;
	}
	TSpecList_UnlocateItem(&iself->fList, in_pix);
	TWidgetPref_Unlocate(self);
	return needless;
}

static slim_int
TWidgetPref_SerializeCacheEntry(TWidgetPref self, TWidgetPrefCookie *inout_cookie, slim_pix in_pix, 
	slim_byte *out_buf, slim_int in_buf_len, slim_int *out_write_len)
{
	iTWidgetPref *iself;
	TWidgetPrefItem *entry;
	slim_int offset;
	slim_int ret;

	ret = SLIM_E_GENERIC;
	iself = TWidgetPref_Lock(self);
	entry = TSpecList_LockItem(&iself->fList, in_pix);

	offset = 0;

	switch (inout_cookie->fState) {
	case SLIM_WIDGET_PREF_COOKIE_STATE_KEYLEN1:
		if (SLIM_WIDGET_PREF_32BIT_DATA_SIZE > in_buf_len - offset) {
			ret = SLIM_E_WOULDBLOCK;
			break;
		}
		SLIM_POKE_32_BE_UA(out_buf + offset, entry->fKeyLen);
		offset += SLIM_WIDGET_PREF_32BIT_DATA_SIZE;
		inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_VALUELEN1;
		/* fall through */
	case SLIM_WIDGET_PREF_COOKIE_STATE_VALUELEN1:
		if (SLIM_WIDGET_PREF_32BIT_DATA_SIZE > in_buf_len - offset) {
			ret = SLIM_E_WOULDBLOCK;
			break;
		}
		if (entry->fPreferenceType == SLIM_WIDGET_PREF_TYPE_W3C_PSUEDOREMOVED) {
			entry->fValueLen = SLIM_WIDGET_PREF_ENTRY_PSUEDOREMOVED_FLAG;
		}
		SLIM_POKE_32_BE_UA(out_buf + offset, entry->fValueLen);
		if (entry->fPreferenceType == SLIM_WIDGET_PREF_TYPE_W3C_PSUEDOREMOVED) {
			entry->fValueLen = 0;
		}
		offset += SLIM_WIDGET_PREF_32BIT_DATA_SIZE;
		inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_KEY;
		/* fall through */
	case SLIM_WIDGET_PREF_COOKIE_STATE_KEY:
		if (entry->fKeyLen - inout_cookie->fRemain > in_buf_len - offset) {
			slim_memcpy(out_buf + offset, entry->fKey + inout_cookie->fRemain, in_buf_len - offset);
			inout_cookie->fRemain += in_buf_len - offset;
			offset += in_buf_len - offset;
			ret = SLIM_E_WOULDBLOCK;
			break;
		} else {
			slim_memcpy(out_buf + offset, entry->fKey + inout_cookie->fRemain, entry->fKeyLen - inout_cookie->fRemain);
			offset += entry->fKeyLen - inout_cookie->fRemain;
			inout_cookie->fRemain = 0;
		}
		inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_VALUE;
		/* fall through */
	case SLIM_WIDGET_PREF_COOKIE_STATE_VALUE:
		if (entry->fValueLen - inout_cookie->fRemain > in_buf_len - offset) {
			slim_memcpy(out_buf + offset, entry->fValue + inout_cookie->fRemain, in_buf_len - offset);
			inout_cookie->fRemain += in_buf_len - offset;
			offset += in_buf_len - offset;
			ret = SLIM_E_WOULDBLOCK;
			break;
		} else {
			slim_memcpy(out_buf + offset, entry->fValue + inout_cookie->fRemain, entry->fValueLen - inout_cookie->fRemain);
			offset += entry->fValueLen - inout_cookie->fRemain;
			inout_cookie->fRemain = 0;
		}
		inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_KEYLEN1;
		ret = SLIM_E_OK;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	TSpecList_UnlockItem(&iself->fList, in_pix);
	TWidgetPref_Unlock(self);

	if (out_write_len) {
		*out_write_len = offset;
	}
	return ret;
}

void
TWidgetPref_BeginSerialize(TWidgetPref self, TWidgetPrefCookie *inout_cookie)
{
	iTWidgetPref *iself;

	TWidgetPrefCookie_Initialize(inout_cookie, SLIM_WIDGET_PREF_COOKIE_TYPE_SAVE);

	iself = TWidgetPref_Locate(self);
	iself->fDirty = slim_false;
	iself->fNeedGarbageSweep = slim_false;
	inout_cookie->fSerializePix = TSpecList_First(&iself->fList);
	TWidgetPref_Unlocate(self);
}

slim_int
TWidgetPref_Serialize(TWidgetPref self, TWidgetPrefCookie *inout_cookie,
	slim_char *out_buf, slim_int in_len, slim_int *out_len)
{
	iTWidgetPref *iself;
	slim_int offset;
	slim_char *buf;
	slim_pix pix;
	slim_int ret;
	slim_int write_len;

	iself = TWidgetPref_Lock(self);

	SLIM_ASSERT(inout_cookie != slim_nil);
	SLIM_ASSERT(inout_cookie->fType == SLIM_WIDGET_PREF_COOKIE_TYPE_SAVE);

	ret = SLIM_E_WOULDBLOCK;
	buf = out_buf;
	offset = 0;

	pix = inout_cookie->fSerializePix;
	while (pix != slim_pix_nil) {
		if (TWidgetPref_NeedlessToSerialize(self, pix)) {
			pix = TSpecList_Next(&iself->fList, pix);
			continue;
		}
		ret = TWidgetPref_SerializeCacheEntry(self, inout_cookie, pix, buf + offset, in_len - offset, &write_len);
		offset += write_len;
		if (ret != SLIM_E_OK) {
			break;
		}
		pix = TSpecList_Next(&iself->fList, pix);
	}

	inout_cookie->fSerializePix = pix;
	inout_cookie->fTotal += offset;
	SLIM_WIDGET_PREF_DP(("[PrefCacheLib] INFO: Saving Pref...  Write %dbytes (Total %d/%d)",
		offset, inout_cookie->fTotal, iself->fTotalSize));

	if (pix == slim_pix_nil) {
		ret = SLIM_E_OK;
	}

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	if (pix != slim_pix_nil) {
		TWidgetPref_Unlock(self);
		return SLIM_E_WOULDBLOCK;
	}

	ret = TWidgetPref_BONDISerializePromptStorage(self, inout_cookie, buf + offset, in_len - offset, &write_len);
	offset += write_len;

#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	TWidgetPref_Unlock(self);

	*out_len = offset;

	return ret;
}

void
TWidgetPref_EndSerialize(TWidgetPref self, TWidgetPrefCookie *inout_cookie)
{
	TWidgetPrefCookie_Finalize(inout_cookie);
}

void
TWidgetPref_BeginDeserialize(TWidgetPref self, TWidgetPrefCookie *inout_cookie)
{
	TWidgetPrefCookie_Initialize(inout_cookie, SLIM_WIDGET_PREF_COOKIE_TYPE_LOAD);
}

slim_int
TWidgetPref_Deserialize(TWidgetPref self, TWidgetPrefCookie *inout_cookie,
	slim_char *in_buf, slim_int in_len)
{
	iTWidgetPref *iself;
	slim_int readsize;
	slim_int offset;
	slim_char *buf;
	slim_int ret;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_opaque security_execution;
	slim_int read_len;
#endif

	SLIM_ASSERT(inout_cookie != slim_nil);
	SLIM_ASSERT(inout_cookie->fType == SLIM_WIDGET_PREF_COOKIE_TYPE_LOAD);

	buf = in_buf;
	readsize = in_len;
	inout_cookie->fTotal += readsize;
	ret = SLIM_E_OK;
	offset = 0;

	while (readsize - offset  > 0) {
		switch (inout_cookie->fState) {
		case SLIM_WIDGET_PREF_COOKIE_STATE_KEYLEN1:
			if (*(buf + offset) == SLIM_CONFIG_WIDGET_STATISTICS_OBSOLETE_PREFERENCE_SEPARATOR) {
				/*The data after this separator is obsolete statistics data. Then ignore the data from here.*/
				inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_IN_OBSOLETE_PREFERENCE;
				break;
			}
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
			if (*(buf + offset) == SLIM_CONFIG_WIDGET_BONDI_STORAGE_PREFERENCE_SEPARATOR) {
				inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_BONDI_PROMPTSTORAGE;
				break;
			}
#endif
			inout_cookie->fKeyLen |= (*(buf + offset++) << 24);
			if (offset >= readsize) {
				inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_KEYLEN2;
				break;
			}
			/* fall through */
		case SLIM_WIDGET_PREF_COOKIE_STATE_KEYLEN2:
			inout_cookie->fKeyLen |= (*(buf + offset++) << 16);
			if (offset >= readsize) {
				inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_KEYLEN3;
				break;
			}
			/* fall through */
		case SLIM_WIDGET_PREF_COOKIE_STATE_KEYLEN3:
			inout_cookie->fKeyLen |= (*(buf + offset++) << 8);
			if (offset >= readsize) {
				inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_KEYLEN4;
				break;
			}
			/* fall through */
		case SLIM_WIDGET_PREF_COOKIE_STATE_KEYLEN4:
			inout_cookie->fKeyLen |= (*(buf + offset++) << 0);
			SLIM_ASSERT(inout_cookie->fKeyLen > 0);
			inout_cookie->fKey = slim_memory_alloc(inout_cookie->fKeyLen);
			if (inout_cookie->fKey == slim_nil) {
				ret = SLIM_E_NOMEM;
				goto error_exit;
			}
			if (offset >= readsize) {
				inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_VALUELEN1;
				break;
			}
			/* fall through */
		case SLIM_WIDGET_PREF_COOKIE_STATE_VALUELEN1:
			inout_cookie->fValueLen |= (*(buf + offset++) << 24);
			if (offset >= readsize) {
				inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_VALUELEN2;
				break;
			}
			/* fall through */
		case SLIM_WIDGET_PREF_COOKIE_STATE_VALUELEN2:
			inout_cookie->fValueLen |= (*(buf + offset++) << 16);
			if (offset >= readsize) {
				inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_VALUELEN3;
				break;
			}
			/* fall through */
		case SLIM_WIDGET_PREF_COOKIE_STATE_VALUELEN3:
			inout_cookie->fValueLen |= (*(buf + offset++) << 8);
			if (offset >= readsize) {
				inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_VALUELEN4;
				break;
			}
			/* fall through */
		case SLIM_WIDGET_PREF_COOKIE_STATE_VALUELEN4:
			inout_cookie->fValueLen |= (*(buf + offset++) << 0);
			if (inout_cookie->fValueLen == SLIM_WIDGET_PREF_ENTRY_PSUEDOREMOVED_FLAG) {
				inout_cookie->fPreferenceType = SLIM_WIDGET_PREF_TYPE_W3C_PSUEDOREMOVED;
				inout_cookie->fValueLen = 0;
			}
			SLIM_ASSERT(inout_cookie->fValueLen >= 0);
			inout_cookie->fValue = slim_memory_alloc(inout_cookie->fValueLen);
			if (inout_cookie->fValue == slim_nil) {
				ret = SLIM_E_NOMEM;
				goto error_exit;
			}
			if (offset >= readsize) {
				inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_KEY;
				break;
			}
			/* fall through */
		case SLIM_WIDGET_PREF_COOKIE_STATE_KEY:
			if (readsize - offset < inout_cookie->fKeyLen - inout_cookie->fRemain) {
				slim_memcpy(inout_cookie->fKey + inout_cookie->fRemain, buf + offset, readsize - offset);
				inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_KEY;
				inout_cookie->fRemain += readsize - offset;
				offset += readsize - offset;
				break;
			} else {
				slim_memcpy(inout_cookie->fKey + inout_cookie->fRemain, buf + offset,
					inout_cookie->fKeyLen - inout_cookie->fRemain);
				offset += inout_cookie->fKeyLen - inout_cookie->fRemain;
				inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_VALUE;
				inout_cookie->fRemain = 0;
			}
			/* fall through */
		case SLIM_WIDGET_PREF_COOKIE_STATE_VALUE:
			if (readsize - offset < inout_cookie->fValueLen - inout_cookie->fRemain) {
				slim_memcpy(inout_cookie->fValue + inout_cookie->fRemain, buf + offset, readsize - offset);
				inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_VALUE;
				inout_cookie->fRemain += readsize - offset;
				offset += readsize - offset;
				break;
			} else {
				slim_memcpy(inout_cookie->fValue + inout_cookie->fRemain, buf + offset,
					inout_cookie->fValueLen - inout_cookie->fRemain);
				offset += inout_cookie->fValueLen - inout_cookie->fRemain;
				inout_cookie->fRemain = 0;
			}
			if (inout_cookie->fPreferenceType == SLIM_WIDGET_PREF_TYPE_W3C_PSUEDOREMOVED) {
				ret = TWidgetPref_Set(self, inout_cookie->fKey, inout_cookie->fKeyLen,
					inout_cookie->fValue, inout_cookie->fValueLen, SLIM_WIDGET_PREF_TYPE_W3C_PSUEDOREMOVED);
			} else {
				ret = TWidgetPref_Set(self, inout_cookie->fKey, inout_cookie->fKeyLen,
					inout_cookie->fValue, inout_cookie->fValueLen, SLIM_WIDGET_PREF_TYPE_UNSPECIFIED);
			}
			if (ret != SLIM_E_OK) {
				goto error_exit;
			}
			inout_cookie->fKeyLen = 0;
			inout_cookie->fValueLen = 0;
			slim_memory_free(inout_cookie->fKey);
			inout_cookie->fKey = slim_nil;
			slim_memory_free(inout_cookie->fValue);
			inout_cookie->fValue = slim_nil;
			inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_KEYLEN1;
			inout_cookie->fPreferenceType = SLIM_WIDGET_PREF_TYPE_UNSPECIFIED;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
			break;
		case SLIM_WIDGET_PREF_COOKIE_STATE_BONDI_PROMPTSTORAGE:
			iself = TWidgetPref_Locate(self);
			security_execution = TWidgetContent_SecurityExecution(iself->fWidgetContent);
			TWidgetPref_Unlocate(self);
			ret = TBONDISecurityExecution_DeserializePromptStorage((TBONDISecurityExecution)security_execution, &inout_cookie->fBONDIPromptCookie,
				buf + offset, in_len - offset, &read_len);
			if (ret == SLIM_E_WOULDBLOCK) {
				inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_BONDI_PROMPTSTORAGE;
			} else if (ret == SLIM_E_OK) {
				inout_cookie->fState = SLIM_WIDGET_PREF_COOKIE_STATE_KEYLEN1;
			} else {
				goto error_exit;
			}
			offset += read_len;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
			break;
		case SLIM_WIDGET_PREF_COOKIE_STATE_IN_OBSOLETE_PREFERENCE:
			offset = readsize;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}

	/* Off Dirty flag because it is on by TWidgetPref_Set() */
	iself = TWidgetPref_Locate(self);
	iself->fDirty = slim_false;
	TWidgetPref_Unlocate(self);

	return SLIM_E_OK;

error_exit:
	return ret;
}

void
TWidgetPref_EndDeserialize(TWidgetPref self, TWidgetPrefCookie *inout_cookie)
{
	TWidgetPrefCookie_Finalize(inout_cookie);
}

#else
typedef slim_int slim_avoid_compile_error;
#endif /* SLIM_CONFIG_USE_WIDGET */
