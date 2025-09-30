/*
	slim_multi_hash.c
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#define TBucketInfo_HasNextLevel(bucket) ((bucket)->fCount < 0)

#define SLIM_HASH_TABLE_BUCKET_MAX_ITEMS (10) /* maximum number of item in a bucket */
#ifndef SLIM_HASH_TABLE_BUCKET_MAX_LEVEL_ITEMS 
#define SLIM_HASH_TABLE_BUCKET_MAX_LEVEL_ITEMS (SLIM_SHORT_MAX) /* maximum number of item in a max level table */
#endif
#define SLIM_HASH_TABLE_EXPANSION_FACTOR (2)

struct TBucketInfo_ {
	slim_opaque fItem;
	slim_int fCount;
};
typedef struct TBucketInfo_ TBucketInfo;

#ifdef SLIM_CONFIG_DEBUG_MULTITABLE_HASH_DISTRIBUTION
void
TMultiTableHash_DebugInitDistribution(TMultiTableHash *self)
{
	self->fFinds = self->fSkips = 0;
	self->fDebugItems = self->fDebugMaxItems = 0;
}

static slim_bool
THashTableNode_DebugEnableDistribution(THashTableNode *self)
{
	self->fDistribution = slim_memory_alloc(self->fTableSize * sizeof(slim_short));
	if (self->fDistribution == slim_nil)
		return slim_false;
	slim_memset(self->fDistribution, 0, self->fTableSize * sizeof(slim_short));
	return slim_true;
}

void
TMultiTableHash_DebugDumpDistribution(TMultiTableHash *self)
{
	THashTableNode *node;
	slim_int i, j, d = 0;

	if (self->fFinds > 0) {
		d = self->fSkips * 100 / self->fFinds;
	}
	SLIM_DPW(("TMultiTableHash 0x%p, max=%d, average=%d.%02d (%d/%d)\n",
			  self, self->fDebugMaxItems, d / 100, SLIM_POSITIVE_MOD(d, 100), self->fSkips, self->fFinds));
	for (i = 0; i <= self->fMaxTableLevel; i++) {
		node = &self->fTableNode[i];
		if (node->fDistribution) {
			SLIM_DPW(("level=%d, size=%d, item=%d [", i, node->fTableSize, node->fItemCount));
			for (j = 0; j < node->fTableSize; j++) {
				SLIM_DPW(("%d ", node->fDistribution[j]));
			}
			SLIM_DPW(("]\n"));
		}
	}
}
#endif

static slim_bool
THashTableNode_Initialize(THashTableNode *self, slim_int in_table_size)
{
	slim_handle h;

	SLIM_FROM_PUSH(SLIM_COLL_FROM_MULTITABLE_HASH);
	h = slim_handle_zeroalloc(in_table_size * sizeof(TBucketInfo));
	SLIM_FROM_POP();
	if (h == slim_nil) {
		return slim_false;
	}

	self->fHashTable = h;
	self->fTableSize = in_table_size;
	self->fTableSizeMask = 0;
	if (SLIM_POWEROF2(in_table_size)) {
		self->fTableSizeMask = in_table_size - 1;
	}
	self->fItemCount = 0;
#ifdef SLIM_CONFIG_DEBUG_MULTITABLE_HASH_DISTRIBUTION
	self->fDistribution = slim_nil;
#ifndef SLIM_CONFIG_DEBUG_MULTITABLE_HASH_SELECTIVE_DISTRIBUTION
	(void)THashTableNode_DebugEnableDistribution(self);
#endif
#endif

	return slim_true;
}

slim_bool 
TMultiTableHash_Initialize(TMultiTableHash *self, slim_short in_max_table_level,
	slim_int in_table_size, slim_int in_next_offset, slim_opaque in_item_coll, slim_opaque in_key_coll,
	THashGetKeyProc in_get_key_proc,
	THashItemHashProc in_item_hash_proc, THashExtHashProc in_ext_hash_proc,
	THashEqualProc in_equal_proc,
	THashLockItemProc in_lock_item_proc, THashUnlockItemProc in_unlock_item_proc, THashTableNode *in_node)
{
	slim_int i;

	self->fTableNode = in_node;
	slim_memset(in_node, 0, in_max_table_level * sizeof(THashTableNode));
	if (!THashTableNode_Initialize(&self->fTableNode[0], in_table_size)) {
		return slim_false;
	}
	for (i = 0; i < in_max_table_level; i++) {
		self->fTableNode[i].fLevel = i;
	}
	self->fMaxTableLevel = (slim_short)(in_max_table_level - 1);
	self->fNextOffset = (slim_short)in_next_offset;
	self->fItemColl = in_item_coll;
	self->fKeyColl = in_key_coll;
	self->fGetKeyProc = in_get_key_proc;
	self->fItemHashProc = in_item_hash_proc;
	self->fExtHashProc = in_ext_hash_proc;
	self->fEqualProc1 = in_equal_proc;
	self->fLockItemProc = in_lock_item_proc;
	self->fUnlockItemProc = in_unlock_item_proc;
#ifdef SLIM_CONFIG_DEBUG_MULTITABLE_HASH_DISTRIBUTION
	self->fFinds = self->fSkips = 0;
	self->fDebugItems = self->fDebugMaxItems = 0;
#endif
	return slim_true;
}

static void
THashTableNode_Finalize(THashTableNode *self)
{
	slim_handle_free(self->fHashTable);
	self->fHashTable = slim_nil;
	self->fTableSize = 0;
	self->fTableSizeMask = 0;
#ifdef SLIM_CONFIG_DEBUG_MULTITABLE_HASH_DISTRIBUTION
	if (self->fDistribution) {
		slim_memory_free(self->fDistribution);
		self->fDistribution = slim_nil;
	}
#endif
}

void
TMultiTableHash_Finalize(TMultiTableHash *self)
{
	slim_int i;

	/* free all children tables */
	SLIM_ASSERT(self->fTableNode[0].fHashTable != slim_nil);
	for (i = self->fMaxTableLevel; i >= 0; i--) {
		if (self->fTableNode[i].fHashTable != slim_nil) {
			THashTableNode_Finalize(&self->fTableNode[i]);
		}
	}
#ifdef SLIM_CONFIG_DEBUG
	slim_memset(self, 0xcc, sizeof (TMultiTableHash));
#endif
}

static void
TMultiTableHash_GetNodeAndBucketInfo(TMultiTableHash *self, slim_int in_full_hash, THashTableNode *in_start_node, THashTableNode **out_table_node, slim_int *out_hash, slim_int *out_hash_root)
{
	THashTableNode *table_node;
	slim_int hash, level;
	TBucketInfo *table;

	table_node = in_start_node;
	if (table_node->fTableSizeMask) {
		hash = in_full_hash & table_node->fTableSizeMask;
	} else {
		hash = SLIM_POSITIVE_MOD(in_full_hash, table_node->fTableSize);
	}
	if (out_hash_root) {
		*out_hash_root = hash;
	}
	table = slim_handle_locate(table_node->fHashTable);
	for (level = in_start_node->fLevel; table[hash].fCount < 0; level++) {
		slim_handle_unlocate(table_node->fHashTable);
		table_node = &self->fTableNode[level];
		table = slim_handle_locate(table_node->fHashTable);

		if (table_node->fTableSizeMask) {
			hash = in_full_hash & table_node->fTableSizeMask;
		} else {
#ifdef ASE_SLIM_DIV_BY_ZERO_EXCEPTION		
			if (table_node->fTableSize)
#endif			
			hash = SLIM_POSITIVE_MOD(in_full_hash, table_node->fTableSize);
		}
	}
	slim_handle_unlocate(table_node->fHashTable);
	*out_table_node = table_node;
	*out_hash = hash;
}

static slim_bool
TMultiTableHash_ExpansionHashTable(TMultiTableHash *self, THashTableNode *in_parent_node, slim_opaque in_item)
{
	THashTableNode *child_node, *table_node;
	slim_int child_table_size;
	void *parent_iitem;
	slim_opaque parent_item_key, curr, next, prev;
	slim_int new_full_hash, hash;
	TBucketInfo *child_info, *table;
#ifdef SLIM_CONFIG_DEBUG_MULTITABLE_HASH_DISTRIBUTION
	slim_int old_hash;
#endif

	child_node = &self->fTableNode[in_parent_node->fLevel + 1];
	if (child_node->fHashTable == slim_nil) {
		/* create new hash table */
		child_table_size = in_parent_node->fTableSize * SLIM_HASH_TABLE_EXPANSION_FACTOR;
		if (!THashTableNode_Initialize(child_node, child_table_size)) {
			return slim_false;
		}
	}

	curr = in_item;

	while (curr) {
		parent_iitem = (*self->fLockItemProc)(self->fItemColl, curr);
		parent_item_key = (*self->fGetKeyProc)(parent_iitem);
		new_full_hash = (*self->fItemHashProc)(self->fKeyColl, parent_item_key);
		next = *(slim_opaque *)((slim_byte *)parent_iitem + self->fNextOffset);
		(*self->fUnlockItemProc)(self->fItemColl, curr);

		/* rehash */
		TMultiTableHash_GetNodeAndBucketInfo(self, new_full_hash, child_node, &table_node, &hash, slim_nil);

		/* insert to new table */
		table = slim_handle_locate(table_node->fHashTable);
		child_info = &table[hash];
		prev = child_info->fItem;
		child_info->fItem = curr;
		child_info->fCount++;
		slim_handle_unlocate(table_node->fHashTable);
		parent_iitem = (*self->fLockItemProc)(self->fItemColl, curr);
		*(slim_opaque *)((slim_byte *)parent_iitem + self->fNextOffset) = prev;
		(*self->fUnlockItemProc)(self->fItemColl, curr);
		in_parent_node->fItemCount--;
		table_node->fItemCount++;
#ifdef SLIM_CONFIG_DEBUG_MULTITABLE_HASH_DISTRIBUTION
		if (in_parent_node->fTableSizeMask) {
			old_hash = new_full_hash & in_parent_node->fTableSizeMask;
		} else {
			old_hash = SLIM_POSITIVE_MOD(new_full_hash, in_parent_node->fTableSize);
		}
		if (in_parent_node->fDistribution) {
			in_parent_node->fDistribution[old_hash]--;
		}
		if (table_node->fDistribution) {
			table_node->fDistribution[hash]++;
		}
#endif
		curr = next;
	}

	return slim_true;
}

slim_opaque
TMultiTableHash_Find(TMultiTableHash *self, slim_opaque in_ext_key, slim_int *out_hash)
{
	THashTableNode *table_node;
	slim_int full_hash, hash;
	void *iitem;
	slim_opaque item_key, p, next;
	TBucketInfo *info, *table;

#ifdef SLIM_CONFIG_DEBUG_MULTITABLE_HASH_DISTRIBUTION
	self->fFinds++;
	self->fSkips++;
#endif	
	full_hash = (*self->fExtHashProc)(in_ext_key);
	TMultiTableHash_GetNodeAndBucketInfo(self, full_hash, &self->fTableNode[0], &table_node, &hash, slim_nil);
	if (out_hash != slim_nil) {
		*out_hash = full_hash;
	}
	table = slim_handle_locate(table_node->fHashTable);
	info = &table[hash];
	p = info->fItem;
	slim_handle_unlocate(table_node->fHashTable);
	while (p) {
		iitem = (*self->fLockItemProc)(self->fItemColl, p);
		item_key = (*self->fGetKeyProc)(iitem);
		if ((*self->fEqualProc1)(self->fKeyColl, item_key, in_ext_key, full_hash)) {
			(*self->fUnlockItemProc)(self->fItemColl, p);
			return p;
		}
		next = *(slim_opaque *)((slim_byte *)iitem + self->fNextOffset);
		(*self->fUnlockItemProc)(self->fItemColl, p);
		p = next;
#ifdef SLIM_CONFIG_DEBUG_MULTITABLE_HASH_DISTRIBUTION
		self->fSkips++;
#endif	
	}

	return slim_nil;
}

slim_bool
TMultiTableHash_Insert(TMultiTableHash *self, slim_opaque in_item, void *in_iitem, slim_int in_full_hash)
{
	THashTableNode *start_node, *table_node;
	TBucketInfo *info, *table;
	slim_opaque item;
	slim_int hash;

	start_node = &self->fTableNode[0];
	TMultiTableHash_GetNodeAndBucketInfo(self, in_full_hash, start_node, &table_node, &hash, slim_nil);

	table = slim_handle_lock(table_node->fHashTable);
	info = &table[hash];
	if (table_node->fLevel < self->fMaxTableLevel) {
		if (info->fCount >= SLIM_HASH_TABLE_BUCKET_MAX_ITEMS) {
			item = info->fItem;
			if (!TMultiTableHash_ExpansionHashTable(self, table_node, item)) {
				slim_handle_unlock(table_node->fHashTable);
				return slim_false;
			}
			/* update parent bucket */
			info->fItem = slim_nil;
			info->fCount = -1;
			slim_handle_unlock(table_node->fHashTable);
			TMultiTableHash_GetNodeAndBucketInfo(self, in_full_hash, &self->fTableNode[table_node->fLevel + 1], &table_node, &hash, slim_nil);
			table = slim_handle_locate(table_node->fHashTable);
			info = &table[hash];
			*(slim_opaque *)((slim_byte *)in_iitem + self->fNextOffset) = info->fItem;
			info->fItem = in_item;
			info->fCount++;
			slim_handle_unlocate(table_node->fHashTable);
			goto next;
		}
	} else {
		if (info->fCount >= SLIM_HASH_TABLE_BUCKET_MAX_LEVEL_ITEMS) {
			slim_handle_unlock(table_node->fHashTable);
			return slim_false;
		}
	}
	
	*(slim_opaque *)((slim_byte *)in_iitem + self->fNextOffset) = info->fItem;
	info->fItem = in_item;
	info->fCount++;
	slim_handle_unlock(table_node->fHashTable);
next:
	table_node->fItemCount++;
#ifdef SLIM_CONFIG_DEBUG_MULTITABLE_HASH_DISTRIBUTION
	self->fDebugItems++;
	if (self->fDebugItems > self->fDebugMaxItems) {
		self->fDebugMaxItems = self->fDebugItems;
	}
	if (table_node->fDistribution) {
		table_node->fDistribution[hash]++;
	}
#endif
	return slim_true;
}

static void
THashTableNode_ClearItemCount(THashTableNode *self)
{
	TBucketInfo *info, *table;
	slim_int i;

	table = slim_handle_locate(self->fHashTable);
	for (i = 0; i < self->fTableSize; i++) {
		info = &table[i];
		if (TBucketInfo_HasNextLevel(info)) {
			info->fCount = 0;
		}
	}
	slim_handle_unlocate(self->fHashTable);
}

static void
TMultiTableHash_DeleteHashTable(TMultiTableHash *self)
{
	slim_int i;
	slim_bool delete_table;

	delete_table = slim_false;
	for (i = self->fMaxTableLevel; i > 0; i--) {
		if (self->fTableNode[i].fHashTable != slim_nil) {
			if (self->fTableNode[i].fItemCount != 0) {
				if (delete_table) {
					/* clear expansion talbe */
					THashTableNode_ClearItemCount(&self->fTableNode[i]);
				}
				return;
			}
			THashTableNode_Finalize(&self->fTableNode[i]);
			delete_table = slim_true;
		}
	}
	if (delete_table) {
		/* clear root talbe */
		SLIM_ASSERT(i == 0);
		THashTableNode_ClearItemCount(&self->fTableNode[i]);
	}
}

slim_bool
TMultiTableHash_Remove(TMultiTableHash *self, slim_opaque in_item)
{
	THashTableNode *table_node;
	void *iitem;
	slim_opaque item_key, curr, next, prev;
	TBucketInfo *info, *table;
	slim_int full_hash, hash;

	iitem = (*self->fLockItemProc)(self->fItemColl, in_item);
	item_key = (*self->fGetKeyProc)(iitem);
	full_hash = (*self->fItemHashProc)(self->fKeyColl, item_key);
	(*self->fUnlockItemProc)(self->fItemColl, in_item);

	TMultiTableHash_GetNodeAndBucketInfo(self, full_hash, &self->fTableNode[0], &table_node, &hash, slim_nil);
	table = slim_handle_locate(table_node->fHashTable);
	info = &table[hash];
	curr = info->fItem;
	slim_handle_unlocate(table_node->fHashTable);
	prev = slim_nil;
	while (curr) {
		iitem = (*self->fLockItemProc)(self->fItemColl, curr);
		next = *(slim_opaque *)((slim_byte *)iitem + self->fNextOffset);
		(*self->fUnlockItemProc)(self->fItemColl, curr);
		if (in_item == curr) {
			if (prev) {
				iitem = (*self->fLockItemProc)(self->fItemColl, prev);
				*(slim_opaque *)((slim_byte *)iitem + self->fNextOffset) = next;
				(*self->fUnlockItemProc)(self->fItemColl, prev);
			}
			table = slim_handle_locate(table_node->fHashTable);
			info = &table[hash];
		   	if (!prev) {
				info->fItem = next;
			}
			info->fCount--;
			SLIM_ASSERT(info->fCount >= 0);
			slim_handle_unlocate(table_node->fHashTable);
			table_node->fItemCount--;
#ifdef SLIM_CONFIG_DEBUG_MULTITABLE_HASH_DISTRIBUTION
			self->fDebugItems--;
			if (table_node->fDistribution) {
				table_node->fDistribution[hash]--;
				SLIM_ASSERT(table_node->fDistribution[hash] >= 0);
			}
#endif	
			SLIM_ASSERT(table_node->fItemCount >= 0);
			if (table_node->fItemCount == 0) {
				TMultiTableHash_DeleteHashTable(self);
			}
			return slim_true;
		}
		prev = curr;
		curr = next;
	}
	return slim_false;
}

