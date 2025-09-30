/*
	slim_cert_memdbs.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

struct TMemCertStoreItem_ {
	slim_int fFlag;
	slim_int fCertType;
	slim_handle fName;
	slim_int fNameLen;
	slim_handle fData;
	slim_int fDataLen;
	slim_int fSerialNumberOfs;
	slim_int fSerialNumberLen;
	slim_int fIssuerOfs;
	slim_int fIssuerLen;
	slim_int fSubjectOfs;
	slim_int fSubjectLen;
	slim_handle fPrKey;
	slim_int fPrKeyLen;
};
typedef struct TMemCertStoreItem_ TMemCertStoreItem;

struct TMemCertStoreEntry_ {
	slim_int fFlag;
	TMemCertStoreItem fItem;
};
typedef struct TMemCertStoreEntry_ TMemCertStoreEntry;

#define SLIM_MEMCERTSTORE_FLAG_USED		0x00000001


/*--------
	Util
 --------*/

static slim_handle
slim_memcertstore_make_hdl(slim_byte *in_buf, slim_int in_len)
{
	slim_handle hdl;

	SLIM_ASSERT(in_buf != slim_nil);
	SLIM_ASSERT(in_len > 0);

	hdl = slim_handle_alloc(in_len);
	if (hdl == slim_nil)
		return slim_nil;

	slim_memcpy(slim_handle_locate(hdl), in_buf, in_len);
	slim_handle_unlocate(hdl);

	return hdl;
}

static void
TMemCertStore_LockItem(TMemCertStore *self, slim_int in_index, TCertStoreItem *out_item)
{
	TMemCertStoreEntry *list;
	TMemCertStoreItem *item;

	list = slim_handle_locate(self->fItemList);
	SLIM_ASSERT((list[in_index].fFlag & SLIM_MEMCERTSTORE_FLAG_USED) != 0);
	item = &list[in_index].fItem;
	out_item->fFlag = item->fFlag;
	out_item->fCertType = item->fCertType;
	out_item->fStoreType = SLIM_CERT_STORE_TYPE_MEM;
	out_item->fName = (item->fName != slim_nil ? slim_handle_lock(item->fName) : slim_nil);
	out_item->fNameLen = item->fNameLen;
	out_item->fData = slim_handle_lock(item->fData);
	out_item->fDataLen = item->fDataLen;
	out_item->fSerialNumberOfs = item->fSerialNumberOfs;
	out_item->fSerialNumberLen = item->fSerialNumberLen;
	out_item->fIssuerOfs = item->fIssuerOfs;
	out_item->fIssuerLen = item->fIssuerLen;
	out_item->fSubjectOfs = item->fSubjectOfs;
	out_item->fSubjectLen = item->fSubjectLen;
	out_item->fPrKey = (item->fPrKey != slim_nil ? slim_handle_lock(item->fPrKey) : slim_nil);
	out_item->fPrKeyLen = item->fPrKeyLen;
	slim_handle_unlocate(self->fItemList);
}

static void
TMemCertStore_UnlockItem(TMemCertStore *self, slim_int in_index)
{
	TMemCertStoreEntry *list;
	TMemCertStoreItem *item;

	list = slim_handle_locate(self->fItemList);
	item = &list[in_index].fItem;
	if (item->fName != slim_nil)
		slim_handle_unlock(item->fName);
	if (item->fData != slim_nil)
		slim_handle_unlock(item->fData);
	if (item->fPrKey != slim_nil)
		slim_handle_unlock(item->fPrKey);
	slim_handle_unlocate(self->fItemList);
}

static void
TMemCertStore_LocateItem(TMemCertStore *self, slim_int in_index, TCertStoreItem *out_item)
{
	TMemCertStoreEntry *list;
	TMemCertStoreItem *item;

	list = slim_handle_locate(self->fItemList);
	SLIM_ASSERT((list[in_index].fFlag & SLIM_MEMCERTSTORE_FLAG_USED) != 0);
	item = &list[in_index].fItem;
	out_item->fFlag = item->fFlag;
	out_item->fCertType = item->fCertType;
	out_item->fName = (item->fName != slim_nil ? slim_handle_locate(item->fName) : slim_nil);
	out_item->fNameLen = item->fNameLen;
	out_item->fData = slim_handle_locate(item->fData);
	out_item->fDataLen = item->fDataLen;
	out_item->fSerialNumberOfs = item->fSerialNumberOfs;
	out_item->fSerialNumberLen = item->fSerialNumberLen;
	out_item->fIssuerOfs = item->fIssuerOfs;
	out_item->fIssuerLen = item->fIssuerLen;
	out_item->fSubjectOfs = item->fSubjectOfs;
	out_item->fSubjectLen = item->fSubjectLen;
	out_item->fPrKey = (item->fPrKey != slim_nil ? slim_handle_locate(item->fPrKey) : slim_nil);
	out_item->fPrKeyLen = item->fPrKeyLen;
	slim_handle_unlocate(self->fItemList);
}

static void
TMemCertStore_UnlocateItem(TMemCertStore *self, slim_int in_index)
{
	TMemCertStoreEntry *list;
	TMemCertStoreItem *item;

	list = slim_handle_locate(self->fItemList);
	item = &list[in_index].fItem;
	if (item->fName != slim_nil)
		slim_handle_unlocate(item->fName);
	if (item->fData != slim_nil)
		slim_handle_unlocate(item->fData);
	if (item->fPrKey != slim_nil)
		slim_handle_unlocate(item->fPrKey);
	slim_handle_unlocate(self->fItemList);
}

static slim_bool
TMemCertStore_CheckDesc(TMemCertStore *self, TCertStoreDesc *in_desc, slim_int in_mode)
{
	TCertStoreDesc *desc;

	if (in_desc == slim_nil)
		return slim_false;

	if ((in_desc->fMode & in_mode) == 0)
		return slim_false;

	desc = self->fHeadDesc;
	while (desc != slim_nil) {
		if (desc == in_desc)
			return slim_true;
		desc = desc->fNext;
	}

	return slim_false;
}

#define TMemCertStore_CheckReadable(self, desc)	TMemCertStore_CheckDesc((self), (TCertStoreDesc *)(desc), SLIM_CERTSTORE_OPENMODE_READ)
#define TMemCertStore_CheckWritable(self, desc)	TMemCertStore_CheckDesc((self), (TCertStoreDesc *)(desc), SLIM_CERTSTORE_OPENMODE_WRITE)

static slim_int
TMemCertStore_DeleteItme(TMemCertStore *self, slim_int in_index)
{
	slim_int result;
	TMemCertStoreEntry *list;
	TMemCertStoreItem *item;

	SLIM_ASSERT(in_index >= 0);
	SLIM_ASSERT(in_index < self->fMaxItems);

	list = slim_handle_locate(self->fItemList);
	if ((list[in_index].fFlag & SLIM_MEMCERTSTORE_FLAG_USED) != 0) {
		item = &list[in_index].fItem;
		if (item->fName != slim_nil)
			slim_handle_free(item->fName);
		if (item->fData != slim_nil)
			slim_handle_free(item->fData);
		if (item->fPrKey != slim_nil)
			slim_handle_free(item->fPrKey);
		slim_memset(item, 0, sizeof(*item));

		list[in_index].fFlag = SLIM_FLAG_NONE;
		self->fCurrentItems--;
		SLIM_ASSERT(self->fCurrentItems >= 0);
		result = SLIM_E_OK;
	} else {
		result = SLIM_E_NOTFOUND;
	}
	slim_handle_unlocate(self->fItemList);

	return result;
}


/*--------------------------
	Certificate Store I/F
 --------------------------*/

static slim_int
TMemCertStore_Open(TCertStore *base, slim_int in_mode, slim_opaque *out_desc)
{
	TMemCertStore *self;
	TCertStoreDesc *desc;

	self = (TMemCertStore *)base;

	desc = slim_memory_alloc(sizeof(*desc));
	if (desc == slim_nil)
		return SLIM_E_NOMEM;

	desc->fMode = in_mode;
	desc->fNext = self->fHeadDesc;
	self->fHeadDesc = desc;

	*out_desc = (slim_opaque)desc;

	return SLIM_E_OK;
}

static void
TMemCertStore_Close(TCertStore *base, slim_opaque in_desc)
{
	TMemCertStore *self;
	TCertStoreDesc *desc, **cur;

	self = (TMemCertStore *)base;
	desc = (TCertStoreDesc *)in_desc;

	for (cur = &self->fHeadDesc; *cur != slim_nil; cur = &(*cur)->fNext) {
		if (*cur == desc) {
			*cur = desc->fNext;
			break;
		}
	}

	slim_memory_free(desc);
}

static slim_int
TMemCertStore_Import(TCertStore *base, slim_opaque in_desc, TCertStoreItem *in_item, slim_opaque *out_id)
{
	slim_int i;
	TMemCertStore *self;
	TMemCertStoreEntry *list;
	TMemCertStoreItem *item;

	self = (TMemCertStore *)base;

	if (!TMemCertStore_CheckWritable(self, in_desc) || 
		in_item == slim_nil || in_item->fData == slim_nil || in_item->fDataLen <= 0) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	if (self->fCurrentItems >= self->fMaxItems)
		return SLIM_CERTSTORE_E_FULL;

	list = slim_handle_lock(self->fItemList);

	for (i = 0; i < self->fMaxItems; ++i) {
		if ((list[i].fFlag & SLIM_MEMCERTSTORE_FLAG_USED) == 0)
			break;
	}
	SLIM_ASSERT(i < self->fMaxItems);

	item = &list[i].fItem;

	item->fFlag = in_item->fFlag;
	item->fCertType = in_item->fCertType;

	if (in_item->fName != slim_nil && in_item->fNameLen > 0) {
		item->fName = slim_memcertstore_make_hdl(in_item->fName, in_item->fNameLen);
		if (item->fName == slim_nil)
			goto err;
		item->fNameLen = in_item->fNameLen;
	} else {
		item->fName = slim_nil;
		item->fNameLen = 0;
	}

	item->fData = slim_memcertstore_make_hdl(in_item->fData, in_item->fDataLen);
	if (item->fData == slim_nil)
		goto err;
	item->fDataLen = in_item->fDataLen;
	item->fSerialNumberOfs = in_item->fSerialNumberOfs;
	item->fSerialNumberLen = in_item->fSerialNumberLen;
	item->fIssuerOfs = in_item->fIssuerOfs;
	item->fIssuerLen = in_item->fIssuerLen;
	item->fSubjectOfs = in_item->fSubjectOfs;
	item->fSubjectLen = in_item->fSubjectLen;

	if (in_item->fPrKey != slim_nil && in_item->fPrKeyLen > 0) {
		item->fPrKey = slim_memcertstore_make_hdl(in_item->fPrKey, in_item->fPrKeyLen);
		if (item->fPrKey == slim_nil)
			goto err;
		item->fPrKeyLen = in_item->fPrKeyLen;
	} else {
		item->fPrKey = slim_nil;
		item->fPrKeyLen = 0;
	}

	list[i].fFlag = SLIM_MEMCERTSTORE_FLAG_USED;

	slim_handle_unlock(self->fItemList);

	self->fCurrentItems++;
	SLIM_ASSERT(self->fCurrentItems <= self->fMaxItems);

	if (out_id != slim_nil)
		*out_id = (slim_opaque)i;

	return SLIM_E_OK;

err:
	if (item->fName != slim_nil)
		slim_handle_free(item->fName);
	if (item->fData != slim_nil)
		slim_handle_free(item->fData);
	if (item->fPrKey != slim_nil)
		slim_handle_free(item->fPrKey);

	slim_memset(item, 0, sizeof(*item));

	slim_handle_unlock(self->fItemList);

	return SLIM_E_NOMEM;
}

static slim_int
TMemCertStore_Delete(TCertStore *base, slim_opaque in_desc, slim_opaque in_id)
{
	slim_int index;
	TMemCertStore *self;

	self = (TMemCertStore *)base;
	index = (slim_int)in_id;

	if (!TMemCertStore_CheckWritable(self, in_desc) || 
		index < 0 || index >= self->fMaxItems) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	return TMemCertStore_DeleteItme(self, index);
}

static slim_int
TMemCertStore_BeginFind(TCertStore *base, slim_opaque in_desc, slim_opaque *out_ctx)
{
	slim_int *ctx;
	TMemCertStore *self;

	self = (TMemCertStore *)base;

	if (!TMemCertStore_CheckReadable(self, in_desc))
		return SLIM_E_GENERIC;

	ctx = slim_memory_alloc(sizeof(slim_int));
	if (ctx == slim_nil)
		return SLIM_E_NOMEM;

	*ctx = 0;
	*out_ctx = (slim_opaque)ctx;

	return SLIM_E_OK;
}

static slim_int
TMemCertStore_FindNext(TCertStore *base, slim_opaque in_desc, slim_opaque in_ctx, TCertFindInfo *in_info, slim_opaque *out_id)
{
	slim_bool found;
	slim_int i, *ctx;
	TMemCertStore *self;
	TMemCertStoreEntry *list;
	TCertStoreItem item;

	self = (TMemCertStore *)base;

	if (!TMemCertStore_CheckReadable(self, in_desc))
		return SLIM_E_GENERIC;

	ctx = (slim_int *)in_ctx;
	i = *ctx;
	if (i >= self->fMaxItems) {
		return SLIM_E_NOTFOUND;
	}
	if (i < 0) {	/* for safety */
		SLIM_ASSERT(i >= 0);
		return SLIM_E_GENERIC;
	}

	found = slim_false;

	list = slim_handle_locate(self->fItemList);
	for (; i < self->fMaxItems; ++i) {
		if ((list[i].fFlag & SLIM_MEMCERTSTORE_FLAG_USED) == 0)
			continue;
		TMemCertStore_LocateItem(self, i, &item);
		found = TCertFindInfo_MatchByItem(in_info, &item);
		TMemCertStore_UnlocateItem(self, i);
		if (found)
			break;
	}
	slim_handle_unlocate(self->fItemList);

	if (!found) {
		*ctx = self->fMaxItems;
		return SLIM_E_NOTFOUND;
	}

	*out_id = (slim_opaque)i;
	*ctx = i + 1;

	return SLIM_E_OK;
}

static void
TMemCertStore_EndFind(TCertStore *base, slim_opaque in_desc, slim_opaque in_ctx)
{
	slim_memory_free((void *)in_ctx);
}

static slim_int
TMemCertStore_OpenItem(TCertStore *base, slim_opaque in_desc, slim_opaque in_id, TCertStoreItem *out_item)
{
	slim_int index, result;
	TMemCertStore *self;
	TMemCertStoreEntry *list;

	SLIM_ASSERT(out_item != slim_nil);

	self = (TMemCertStore *)base;
	index = (slim_int)in_id;

	if (!TMemCertStore_CheckReadable(self, in_desc) || 
		index < 0 || index >= self->fMaxItems) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	list = slim_handle_locate(self->fItemList);
	if ((list[index].fFlag & SLIM_MEMCERTSTORE_FLAG_USED) == 0) {
		result = SLIM_E_NOTFOUND;
	} else {
		TMemCertStore_LockItem(self, index, out_item);
		result = SLIM_E_OK;
	}
	slim_handle_unlocate(self->fItemList);

	return result;
}

static void
TMemCertStore_CloseItem(TCertStore *base, slim_opaque in_desc, slim_opaque in_id, TCertStoreItem *in_item)
{
	slim_int index;
	TMemCertStore *self;
	TMemCertStoreEntry *list;

	SLIM_ASSERT(in_item != slim_nil);

	self = (TMemCertStore *)base;
	index = (slim_int)in_id;

	if (!TMemCertStore_CheckReadable(self, in_desc) || 
		index < 0 || index >= self->fMaxItems) {
		SLIM_ASSERT(slim_false);
		return;
	}

	list = slim_handle_locate(self->fItemList);
	if ((list[index].fFlag & SLIM_MEMCERTSTORE_FLAG_USED) != 0) {
		TMemCertStore_UnlockItem(self, index);
	}
	slim_handle_unlocate(self->fItemList);
}

static slim_int
TMemCertStore_Update(TCertStore *base, slim_opaque in_desc, slim_opaque in_id, 
					 TCertStoreItem *in_item, slim_int in_update)
{
	slim_int index, result;
	slim_handle name, data, key;
	TMemCertStore *self;
	TMemCertStoreEntry *list;

	self = (TMemCertStore *)base;
	index = (slim_int)in_id;

	if (!TMemCertStore_CheckWritable(self, in_desc) ||
		index < 0 || index >= self->fMaxItems || in_item == slim_nil) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	name = data = key = slim_nil;

	list = slim_handle_lock(self->fItemList);

	if ((list[index].fFlag & SLIM_MEMCERTSTORE_FLAG_USED) == 0) {
		result = SLIM_E_NOTFOUND;
		goto end;
	}

	result = SLIM_E_NOMEM;

	if ((in_update & SLIM_CERTSTORE_UPDATE_NAME) != 0) {
		if (in_item->fName != slim_nil && in_item->fNameLen > 0) {
			name = slim_memcertstore_make_hdl(in_item->fName, in_item->fNameLen);
			if (name == slim_nil)
				goto end;
		}
	}
	if ((in_update & SLIM_CERTSTORE_UPDATE_DATA) != 0) {
		if (in_item->fData != slim_nil && in_item->fDataLen > 0) {
			data = slim_memcertstore_make_hdl(in_item->fData, in_item->fDataLen);
			if (data == slim_nil)
				goto end;
		}
	}
	if ((in_update & SLIM_CERTSTORE_UPDATE_PRKEY) != 0) {
		if (in_item->fPrKey != slim_nil && in_item->fPrKeyLen > 0) {
			key = slim_memcertstore_make_hdl(in_item->fPrKey, in_item->fPrKeyLen);
			if (key == slim_nil)
				goto end;
		}
	}

	if ((in_update & SLIM_CERTSTORE_UPDATE_FLAG) != 0) {
		list[index].fItem.fFlag = in_item->fFlag;
	}
	if ((in_update & SLIM_CERTSTORE_UPDATE_CERTTYPE) != 0) {
		list[index].fItem.fCertType = in_item->fCertType;
	}
	if ((in_update & SLIM_CERTSTORE_UPDATE_NAME) != 0) {
		if (list[index].fItem.fName != slim_nil)
			slim_handle_free(list[index].fItem.fName);
		list[index].fItem.fName = name;
		list[index].fItem.fNameLen = in_item->fNameLen;
	}
	if ((in_update & SLIM_CERTSTORE_UPDATE_DATA) != 0) {
		SLIM_ASSERT(list[index].fItem.fData != slim_nil);
		slim_handle_free(list[index].fItem.fData);
		list[index].fItem.fData = data;
		list[index].fItem.fDataLen = in_item->fDataLen;
		list[index].fItem.fSerialNumberOfs = in_item->fSerialNumberOfs;
		list[index].fItem.fSerialNumberLen = in_item->fSerialNumberLen;
		list[index].fItem.fIssuerOfs = in_item->fIssuerOfs;
		list[index].fItem.fIssuerLen = in_item->fIssuerLen;
		list[index].fItem.fSubjectOfs = in_item->fSubjectOfs;
		list[index].fItem.fSubjectLen = in_item->fSubjectLen;
	}
	if ((in_update & SLIM_CERTSTORE_UPDATE_PRKEY) != 0) {
		if (list[index].fItem.fPrKey != slim_nil)
			slim_handle_free(list[index].fItem.fPrKey);
		list[index].fItem.fPrKey = key;
		list[index].fItem.fPrKeyLen = in_item->fPrKeyLen;
	}

	result = SLIM_E_OK;

end:
	if (result != SLIM_E_OK) {
		if (name != slim_nil)
			slim_handle_free(name);
		if (data != slim_nil)
			slim_handle_free(data);
		if (key != slim_nil)
			slim_handle_free(key);
	}

	slim_handle_unlock(self->fItemList);

	return result;
}


/*--------
	API
 --------*/

slim_bool
TMemCertStore_Initialize(TMemCertStore *self, slim_int in_max_items)
{
	slim_handle list;

	list = slim_handle_zeroalloc(sizeof(TMemCertStoreEntry) * in_max_items);
	if (list == slim_nil)
		return slim_false;

	self->fBase.fOpenProc = TMemCertStore_Open;
	self->fBase.fCloseProc = TMemCertStore_Close;
	self->fBase.fImportProc = TMemCertStore_Import;
	self->fBase.fDeleteProc = TMemCertStore_Delete;
	self->fBase.fBeginFindProc = TMemCertStore_BeginFind;
	self->fBase.fFindNextProc = TMemCertStore_FindNext;
	self->fBase.fEndFindProc = TMemCertStore_EndFind;
	self->fBase.fOpenItemProc = TMemCertStore_OpenItem;
	self->fBase.fCloseItemProc = TMemCertStore_CloseItem;
	self->fBase.fUpdateProc = TMemCertStore_Update;

	self->fItemList = list;
	self->fMaxItems = in_max_items;
	self->fCurrentItems = 0;
	self->fHeadDesc = slim_nil;

	return slim_true;
}

void
TMemCertStore_Finalize(TMemCertStore *self)
{
	slim_int i;

	SLIM_ASSERT(self->fHeadDesc == slim_nil);

	for (i = 0; i < self->fMaxItems; ++i)
		TMemCertStore_DeleteItme(self, i);

	slim_handle_free(self->fItemList);
}

#endif /* SLIM_CONFIG_USE_SSL */
