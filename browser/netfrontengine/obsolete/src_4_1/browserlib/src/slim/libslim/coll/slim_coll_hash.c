/*
	slim_coll_hash.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/* API */

void 
THash_Initialize(THash *self,
	slim_int in_table_size, slim_int in_next_offset, slim_opaque in_item_coll, slim_opaque in_key_coll,
	THashGetKeyProc in_get_key_proc,
	THashItemHashProc in_item_hash_proc, THashExtHashProc in_ext_hash_proc,
	THashEqualProc in_equal_proc,
	THashLockItemProc in_lock_item_proc, THashUnlockItemProc in_unlock_item_proc,
	slim_opaque *in_table)
{
	self->fTableOffset = (slim_short)((slim_byte *)in_table - (slim_byte *)self);
	self->fTableSize = (slim_short)in_table_size;
	self->fTableSizeMask = 0;
	if (SLIM_POWEROF2(in_table_size))
		self->fTableSizeMask = (slim_short)(in_table_size - 1);
	self->fNextOffset = (slim_short)in_next_offset;
	self->fItemColl = in_item_coll;
	self->fKeyColl = in_key_coll;
	self->fGetKeyProc = in_get_key_proc;
	self->fItemHashProc = in_item_hash_proc;
	self->fExtHashProc = in_ext_hash_proc;
	self->fEqualProc1 = in_equal_proc;
	self->fLockItemProc = in_lock_item_proc;
	self->fUnlockItemProc = in_unlock_item_proc;
	slim_memset(in_table, 0, in_table_size * sizeof(slim_opaque));
#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
	self->fFinds = self->fSkips = 0;
	self->fDebugItems = self->fDebugMaxItems = 0;
	self->fDistribution = slim_nil;
#ifndef SLIM_CONFIG_DEBUG_HASH_SELECTIVE_DISTRIBUTION
	(void)THash_DebugEnableDistribution(self);
#endif
#endif
}

void
THash_Finalize(THash *self)
{
#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
	THash_DebugDumpDistribution(self);
	if (self->fDistribution)
		slim_memory_free(self->fDistribution);
#endif
#ifdef SLIM_CONFIG_DEBUG
	slim_memset(self, 0xcc, sizeof (THash));
#endif
}

#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
slim_bool
THash_DebugEnableDistribution(THash *self)
{
	self->fDistribution = slim_memory_alloc(self->fTableSize * sizeof(slim_short));
	if (self->fDistribution == slim_nil)
		return slim_false;
	slim_memset(self->fDistribution, 0, self->fTableSize * sizeof(slim_short));
	return slim_true;
}

void
THash_DebugDumpDistribution(THash *self)
{
	if (self->fDistribution) {
		slim_int i;
		slim_int d = 0;
		if (self->fFinds > 0)
			d = self->fSkips * 100 / self->fFinds;
		SLIM_DPW(("THash 0x%p, size=%d, max=%d, average=%d.%02d (%d/%d), len=[",
				  self, self->fTableSize, self->fDebugMaxItems, d / 100,
				  SLIM_POSITIVE_MOD(d, 100), self->fSkips, self->fFinds));
		for (i=0; i<self->fTableSize; i++) {
			SLIM_DPW(("%d ", self->fDistribution[i]));
		}
		SLIM_DP(("]"));
	}
}
#endif

slim_opaque
THash_Find1(THash *self, slim_opaque in_ext_key, slim_int *out_hash)
{
	slim_int full_hash, hash;
	void *iitem;
	slim_opaque item_key, p, next, *table;

#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
	self->fFinds++;
	self->fSkips++;
#endif	
	table = (slim_opaque *)((slim_byte *)self + self->fTableOffset);
	full_hash = (*self->fExtHashProc)(in_ext_key);
	if (self->fTableSizeMask)
		hash = full_hash & self->fTableSizeMask;
	else
		hash = SLIM_POSITIVE_MOD(full_hash, self->fTableSize);
	if (out_hash)
		*out_hash = hash;
	p = table[hash];
	while (p){
		iitem = (*self->fLockItemProc)(self->fItemColl, p);
		item_key = (*self->fGetKeyProc)(iitem);
		if ((*self->fEqualProc1)(self->fKeyColl, item_key, in_ext_key, full_hash)){
			(*self->fUnlockItemProc)(self->fItemColl, p);
			return p;
		}
		next = *(slim_opaque *)((slim_byte *)iitem + self->fNextOffset);
		(*self->fUnlockItemProc)(self->fItemColl, p);
		p = next;
#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
		self->fSkips++;
#endif	
	}
	return slim_nil;
}

void
THash_Insert1(THash *self, slim_opaque in_item, void *in_iitem, slim_int in_hash)
{
	slim_opaque *table;

	table = (slim_opaque *)((slim_byte *)self + self->fTableOffset);
	*(slim_opaque *)((slim_byte *)in_iitem + self->fNextOffset) = table[in_hash];
	table[in_hash] = in_item;
#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
	self->fDebugItems++;
	if (self->fDebugItems > self->fDebugMaxItems)
		self->fDebugMaxItems = self->fDebugItems;
	if (self->fDistribution)
		self->fDistribution[in_hash]++;
#endif	
}

slim_bool
THash_Insert2(THash *self, slim_opaque in_item, slim_opaque *out_item, slim_int in_flag)
{
	void *iitem;
	slim_opaque item_key, p, *table;
	slim_int hash;

	table = (slim_opaque *)((slim_byte *)self + self->fTableOffset);
	iitem = (*self->fLockItemProc)(self->fItemColl, in_item);
	item_key = (*self->fGetKeyProc)(iitem);
	p = THash_Find1(self, item_key, &hash);
	if (p){
		if (in_flag & SLIM_HASH_FLAG_OVERWRITE){
			THash_Remove1(self, p);
			if (out_item)
				*out_item = p;
		}else{
			(*self->fUnlockItemProc)(self->fItemColl, in_item);
			return slim_false;
		}
	}
	*(slim_opaque *)((slim_byte *)iitem + self->fNextOffset) = table[hash];
	table[hash] = in_item;
#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
	self->fDebugItems++;
	if (self->fDebugItems > self->fDebugMaxItems)
		self->fDebugMaxItems = self->fDebugItems;
	if (self->fDistribution)
		self->fDistribution[hash]++;
#endif	
	(*self->fUnlockItemProc)(self->fItemColl, in_item);
	return slim_true;
}

slim_bool
THash_Remove1(THash *self, slim_opaque in_item)
{
	void *iitem;
	slim_opaque item_key, p, next, prev, *table;
	slim_int full_hash, hash;

	table = (slim_opaque *)((slim_byte *)self + self->fTableOffset);
	iitem = (*self->fLockItemProc)(self->fItemColl, in_item);
	item_key = (*self->fGetKeyProc)(iitem);
	full_hash = (*self->fItemHashProc)(self->fKeyColl, item_key);
	(*self->fUnlockItemProc)(self->fItemColl, in_item);

	if (self->fTableSizeMask)
		hash = full_hash & self->fTableSizeMask;
	else
		hash = SLIM_POSITIVE_MOD(full_hash, self->fTableSize);

	p = table[hash];
	prev = slim_nil;
	while (p){
		iitem = (*self->fLockItemProc)(self->fItemColl, p);
		next = *(slim_opaque *)((slim_byte *)iitem + self->fNextOffset);
		if (in_item == p){
			(*self->fUnlockItemProc)(self->fItemColl, p);
			if (prev){
				iitem = (*self->fLockItemProc)(self->fItemColl, prev);
				*(slim_opaque *)((slim_byte *)iitem + self->fNextOffset) = next;
				(*self->fUnlockItemProc)(self->fItemColl, prev);
			}else{
				table[hash] = next;
			}
#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
			self->fDebugItems--;
			if (self->fDistribution) {
				self->fDistribution[hash]--;
				SLIM_ASSERT(self->fDistribution[hash] >= 0);
			}
#endif	
			return slim_true;
		}
		(*self->fUnlockItemProc)(self->fItemColl, p);
		prev = p;
		p = next;
	}
	return slim_false;
}
