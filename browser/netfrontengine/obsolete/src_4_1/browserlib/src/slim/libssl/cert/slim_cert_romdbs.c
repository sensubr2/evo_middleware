/*
	slim_cert_memdbs.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

struct TRomCertStoreEntry_ {
	slim_int fFlag;
	TCertStoreItem fItem;
};
typedef struct TRomCertStoreEntry_ TRomCertStoreEntry;

#define SLIM_ROMCERTSTORE_FLAG_USED	0x00000001


/*---------
	Util
 ---------*/

static slim_bool
TRomCertStore_CheckDesc(TRomCertStore *self, TCertStoreDesc *in_desc, slim_int in_mode)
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

#define TRomCertStore_CheckReadable(self, desc)	TRomCertStore_CheckDesc((self), (TCertStoreDesc *)(desc), SLIM_CERTSTORE_OPENMODE_READ)
#define TRomCertStore_CheckWritable(self, desc)	TRomCertStore_CheckDesc((self), (TCertStoreDesc *)(desc), SLIM_CERTSTORE_OPENMODE_WRITE)


/*--------------------------
	Certificate Store I/F
 --------------------------*/

static slim_int
TRomCertStore_Open(TCertStore *base, slim_int in_mode, slim_opaque *out_desc)
{
	TRomCertStore *self;
	TCertStoreDesc *desc;

	self = (TRomCertStore *)base;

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
TRomCertStore_Close(TCertStore *base, slim_opaque in_desc)
{
	TRomCertStore *self;
	TCertStoreDesc *desc, **cur;

	self = (TRomCertStore *)base;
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
TRomCertStore_Import(TCertStore *base, slim_opaque in_desc, TCertStoreItem *in_item, slim_opaque *out_id)
{
	slim_int i;
	TRomCertStore *self;
	TRomCertStoreEntry *list;

	self = (TRomCertStore *)base;

	if (!TRomCertStore_CheckWritable(self, in_desc) || 
		in_item == slim_nil || in_item->fData == slim_nil || in_item->fDataLen <= 0) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	if (self->fCurrentItems >= self->fMaxItems)
		return SLIM_CERTSTORE_E_FULL;

	list = (TRomCertStoreEntry *)slim_handle_locate(self->fItemList);

	for (i = 0; i < self->fMaxItems; ++i) {
		if ((list[i].fFlag & SLIM_ROMCERTSTORE_FLAG_USED) == 0)
			break;
	}
	SLIM_ASSERT(i < self->fMaxItems);

	list[i].fItem = *in_item;
	list[i].fFlag = SLIM_ROMCERTSTORE_FLAG_USED;

	slim_handle_unlocate(self->fItemList);

	self->fCurrentItems++;
	SLIM_ASSERT(self->fCurrentItems <= self->fMaxItems);

	if (out_id != slim_nil)
		*out_id = (slim_opaque)i;

	return SLIM_E_OK;
}

static slim_int
TRomCertStore_Delete(TCertStore *base, slim_opaque in_desc, slim_opaque in_id)
{
	slim_int index, result;
	TRomCertStore *self;
	TRomCertStoreEntry *list;

	self = (TRomCertStore *)base;
	index = (slim_int)in_id;

	if (!TRomCertStore_CheckWritable(self, in_desc) ||
		index < 0 || index >= self->fMaxItems) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	list = slim_handle_locate(self->fItemList);
	if ((list[index].fFlag & SLIM_ROMCERTSTORE_FLAG_USED) != 0) {
		list[index].fFlag = SLIM_FLAG_NONE;
		slim_memset(&list[index].fItem, 0, sizeof(TCertStoreItem));	/* for safety */

		self->fCurrentItems--;
		SLIM_ASSERT(self->fCurrentItems >= 0);
		result = SLIM_E_OK;
	} else {
		result = SLIM_E_NOTFOUND;
	}
	slim_handle_unlocate(self->fItemList);

	return result;
}

static slim_int
TRomCertStore_BeginFind(TCertStore *base, slim_opaque in_desc, slim_opaque *out_ctx)
{
	slim_int *ctx;
	TRomCertStore *self;

	self = (TRomCertStore *)base;

	if (!TRomCertStore_CheckReadable(self, in_desc))
		return SLIM_E_GENERIC;

	ctx = slim_memory_alloc(sizeof(slim_int));
	if (ctx == slim_nil)
		return SLIM_E_NOMEM;

	*ctx = 0;
	*out_ctx = (slim_opaque)ctx;

	return SLIM_E_OK;
}

static slim_int
TRomCertStore_FindNext(TCertStore *base, slim_opaque in_desc, slim_opaque in_ctx, TCertFindInfo *in_info, slim_opaque *out_id)
{
	slim_bool found;
	slim_int i, *ctx;
	TRomCertStore *self;
	TRomCertStoreEntry *list;

	self = (TRomCertStore *)base;

	if (!TRomCertStore_CheckReadable(self, in_desc))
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
		if ((list[i].fFlag & SLIM_ROMCERTSTORE_FLAG_USED) == 0)
			continue;
		found = TCertFindInfo_MatchByItem(in_info, &list[i].fItem);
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
TRomCertStore_EndFind(TCertStore *base, slim_opaque in_desc, slim_opaque in_ctx)
{
	TRomCertStore *self;

	self = (TRomCertStore *)base;

	SLIM_ASSERT(TRomCertStore_CheckReadable(self, in_desc));

	slim_memory_free((void *)in_ctx);
}

static slim_int
TRomCertStore_OpenItem(TCertStore *base, slim_opaque in_desc, slim_opaque in_id, TCertStoreItem *out_item)
{
	slim_int index, result;
	TRomCertStore *self;
	TRomCertStoreEntry *list;

	SLIM_ASSERT(out_item != slim_nil);

	self = (TRomCertStore *)base;
	index = (slim_int)in_id;

	if (!TRomCertStore_CheckReadable(self, in_desc) || 
		index < 0 || index >= self->fMaxItems) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	list = slim_handle_locate(self->fItemList);
	if ((list[index].fFlag & SLIM_ROMCERTSTORE_FLAG_USED) == 0) {
		result = SLIM_E_NOTFOUND;
	} else {
		*out_item = list[index].fItem;
		result = SLIM_E_OK;
	}
	slim_handle_unlocate(self->fItemList);

	return result;
}

static void
TRomCertStore_CloseItem(TCertStore *base, slim_opaque in_desc, slim_opaque in_id, TCertStoreItem *in_item)
{
}

static slim_int
TRomCertStore_Update(TCertStore *base, slim_opaque in_desc, slim_opaque in_id, 
					 TCertStoreItem *in_item, slim_int in_update)
{
	slim_int index, result;
	TRomCertStore *self;
	TRomCertStoreEntry *list;

	self = (TRomCertStore *)base;
	index = (slim_int)in_id;

	if (!TRomCertStore_CheckWritable(self, in_desc) || 
		index < 0 || index >= self->fMaxItems || in_item == slim_nil) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	list = slim_handle_lock(self->fItemList);

	if ((list[index].fFlag & SLIM_ROMCERTSTORE_FLAG_USED) == 0) {
		result = SLIM_E_NOTFOUND;
		goto end;
	}

	if ((in_update & SLIM_CERTSTORE_UPDATE_FLAG) != 0) {
		list[index].fItem.fFlag = in_item->fFlag;
	}
	if ((in_update & SLIM_CERTSTORE_UPDATE_CERTTYPE) != 0) {
		list[index].fItem.fCertType = in_item->fCertType;
	}
	if ((in_update & SLIM_CERTSTORE_UPDATE_NAME) != 0) {
		list[index].fItem.fName = in_item->fName;
		list[index].fItem.fNameLen = in_item->fNameLen;
	}
	if ((in_update & SLIM_CERTSTORE_UPDATE_DATA) != 0) {
		list[index].fItem.fData = in_item->fData;
		list[index].fItem.fDataLen = in_item->fDataLen;
		list[index].fItem.fSerialNumberOfs = in_item->fSerialNumberOfs;
		list[index].fItem.fSerialNumberLen = in_item->fSerialNumberLen;
		list[index].fItem.fIssuerOfs = in_item->fIssuerOfs;
		list[index].fItem.fIssuerLen = in_item->fIssuerLen;
		list[index].fItem.fSubjectOfs = in_item->fSubjectOfs;
		list[index].fItem.fSubjectLen = in_item->fSubjectLen;
	}
	if ((in_update & SLIM_CERTSTORE_UPDATE_PRKEY) != 0) {
		list[index].fItem.fPrKey = in_item->fPrKey;
		list[index].fItem.fPrKeyLen = in_item->fPrKeyLen;
	}

	result = SLIM_E_OK;

end:
	slim_handle_unlock(self->fItemList);

	return result;
}


/*--------
	API
 --------*/

slim_bool
TRomCertStore_Initialize(TRomCertStore *self, slim_int in_max_items)
{
	slim_handle list;

	list = slim_handle_zeroalloc(sizeof(TRomCertStoreEntry) * in_max_items);
	if (list == slim_nil)
		return slim_false;

	self->fBase.fOpenProc = TRomCertStore_Open;
	self->fBase.fCloseProc = TRomCertStore_Close;
	self->fBase.fImportProc = TRomCertStore_Import;
	self->fBase.fDeleteProc = TRomCertStore_Delete;
	self->fBase.fBeginFindProc = TRomCertStore_BeginFind;
	self->fBase.fFindNextProc = TRomCertStore_FindNext;
	self->fBase.fEndFindProc = TRomCertStore_EndFind;
	self->fBase.fOpenItemProc = TRomCertStore_OpenItem;
	self->fBase.fCloseItemProc = TRomCertStore_CloseItem;
	self->fBase.fUpdateProc = TRomCertStore_Update;

	self->fItemList = list;
	self->fMaxItems = in_max_items;
	self->fCurrentItems = 0;
	self->fHeadDesc = slim_nil;

	return slim_true;
}

void
TRomCertStore_Finalize(TRomCertStore *self)
{
	SLIM_ASSERT(self->fHeadDesc == slim_nil);

	slim_handle_free(self->fItemList);
}

#endif /* SLIM_CONFIG_USE_SSL */
