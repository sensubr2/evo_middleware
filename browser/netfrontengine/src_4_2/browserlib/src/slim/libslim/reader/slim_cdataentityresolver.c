/*
	slim_cdataentityresolver.c
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

static slim_opaque
TCDATAEntityResolverEntry_GetHashKey(void *in_located_item)
{
	return (slim_opaque)(in_located_item);
}

static slim_int
TCDATAEntityResolverEntry_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	slim_int hash_value;

	TCDATAEntityResolverEntry *entry = (TCDATAEntityResolverEntry *)in_item_key;

	hash_value = slim_ss_ihash(TFixedString_Locate(entry->fName), TFixedString_Length(entry->fName));
	TFixedString_Unlocate(entry->fName);

	return hash_value;
}

static slim_int
TCDATAEntityResolverEntry_ExtHash(slim_opaque in_ext_key)
{
	TCDATAEntityResolverExtKey *ext_key = (TCDATAEntityResolverExtKey *)in_ext_key;
	return slim_ss_ihash(ext_key->fKey.s, ext_key->fKey.len);
}

static slim_bool
TCDATAEntityResolverEntry_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, slim_int in_full_hash)
{
	TCDATAEntityResolverEntry *item = (TCDATAEntityResolverEntry *)in_item_key;
	TCDATAEntityResolverExtKey *ext_key = (TCDATAEntityResolverExtKey *)in_ext_key;

	if (ext_key->fFlag & SLIM_CDATAENTITYRESOLVER_FLAG_Strict) {
		return TFixedString_EqualSS(item->fName, ext_key->fKey.s, ext_key->fKey.len);
	} else {
		return TFixedString_IEqualSS(item->fName, ext_key->fKey.s, ext_key->fKey.len);
	}
}

static void *
TCDATAEntityResolverEntry_HashLock(slim_opaque in_item_coll, slim_opaque in_item)
{
	return TTree_LocateItem((TTree *)in_item_coll, (slim_pix)in_item);
}

static void
TCDATAEntityResolverEntry_HashUnlock(slim_opaque in_item_coll, slim_opaque in_item)
{
	TTree_UnlocateItem((TTree *)in_item_coll, (slim_pix)in_item);
}

slim_bool
TCDATAEntityResolver_Initialize(TCDATAEntityResolver *self)
{
	slim_bool ok;
	slim_pix pix;

	THash_Initialize(&self->fHash, SLIM_ENTITY_RESOLVER_HASH_SIZE, SLIM_OFFSETOF(TCDATAEntityResolverEntry, fHashNext),
					 (slim_opaque)&self->fTree, slim_nil,
					 TCDATAEntityResolverEntry_GetHashKey,
					 TCDATAEntityResolverEntry_ItemHash,
					 TCDATAEntityResolverEntry_ExtHash,
					 TCDATAEntityResolverEntry_HashEqual,
					 TCDATAEntityResolverEntry_HashLock,
					 TCDATAEntityResolverEntry_HashUnlock,
					 &self->fHashTable[0]);

	ok = TTree_Initialize(&self->fTree);
	if (!ok) {
		THash_Finalize(&self->fHash);
		SLIM_TRACE();
		return slim_false;
	}

	pix = TTree_NewItem(&self->fTree, 1);
	if (slim_pix_nil == pix) {
		THash_Finalize(&self->fHash);
		TTree_Finalize(&self->fTree);
		return slim_false;
	}
	self->fRoot = pix;

	return slim_true;
}

void
TCDATAEntityResolver_Finalize(TCDATAEntityResolver *self)
{
	slim_pix pix;
	TCDATAEntityResolverEntry *entry;

	pix = TCDATAEntityResolver_FirstEntry(self);
	while (pix != slim_pix_nil) { 
		entry = TCDATAEntityResolver_LockEntry(self, pix);
		TCDATAEntityResolver_RemoveHashEntry(self, pix);
		TFixedString_Delete(entry->fName);
		TFixedString_Delete(entry->fValue);
		TCDATAEntityResolver_UnlockEntry(self, pix);
		pix = TCDATAEntityResolver_NextEntry(self, pix);
	}
	TTree_Finalize(&self->fTree);
	THash_Finalize(&self->fHash);
}

slim_int
TCDATAEntityResolver_RegisterEntity(TCDATAEntityResolver *self, slim_split_ss in_name, slim_split_ss in_value)
{
	TCDATAEntityResolverEntry *entry;
	TFixedString name_str, value_str;
	slim_int hash_val;
	slim_pix pix, item_pix;

	pix = TCDATAEntityResolver_FindEntry(self, &in_name, &hash_val);
	if (pix == slim_pix_nil) {
		item_pix = TCDATAEntityResolver_NewEntry(self);
		if (item_pix == slim_pix_nil) {
			SLIM_TRACE();
			return SLIM_E_NOMEM;
		}
		TCDATAEntityResolver_AppendEntry(self, item_pix);

		name_str = FixedString_NewSS(in_name.s, in_name.len);
		if (!name_str) {
			TCDATAEntityResolver_RemoveEntry(self, item_pix);
			SLIM_TRACE();
			return SLIM_E_NOMEM;
		}
		value_str = FixedString_NewSS(in_value.s, in_value.len);
		if (!value_str) {
			TCDATAEntityResolver_RemoveEntry(self, item_pix);
			TFixedString_Delete(name_str);
			SLIM_TRACE();
			return SLIM_E_NOMEM;
		}
		
		entry = TCDATAEntityResolver_LocateEntry(self, item_pix);
		entry->fName = name_str;
		entry->fValue = value_str;
		TCDATAEntityResolver_InsertEntry(self, item_pix, entry, hash_val);
		TCDATAEntityResolver_UnlocateEntry(self, item_pix);
	}

	return SLIM_E_OK;
}

slim_int
TCDATAEntityResolver_ResolveEntity(TCDATAEntityResolver *self, slim_char *in_ref, slim_int in_ref_len, slim_bool in_is_strict_mode, slim_char *out_entity, slim_int *out_entity_len)
{
	TCDATAEntityResolverExtKey ext_key;
	slim_pix item_pix;
	TCDATAEntityResolverEntry *entry;

	SLIM_SPLIT_SS_SET(ext_key.fKey, in_ref, in_ref_len);
	ext_key.fFlag = SLIM_FLAG_NONE;
	if (in_is_strict_mode) {
		ext_key.fFlag |= SLIM_CDATAENTITYRESOLVER_FLAG_Strict;
	}
	item_pix = TCDATAEntityResolver_FindEntry(self, &ext_key, slim_nil);
	if (item_pix == slim_pix_nil) {
		return SLIM_E_NOTFOUND;
	}
	entry = TCDATAEntityResolver_LockEntry(self, item_pix);
	if (out_entity) {
		slim_memcpy(out_entity, TFixedString_Lock(entry->fValue), TFixedString_Length(entry->fValue));
		TFixedString_Unlock(entry->fValue);
	}
	*out_entity_len = TFixedString_Length(entry->fValue);
	TCDATAEntityResolver_UnlockEntry(self, item_pix);

	return SLIM_E_OK;
}
