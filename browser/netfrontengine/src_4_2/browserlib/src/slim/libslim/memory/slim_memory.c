/*
	slim_memory.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_MEMORY_STANDARD

/* This code contains too much ifdef's... Be careful when you want to change this code... */


#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
void *slim_std_memory_protect_alloc(slim_int in_len);
void slim_std_memory_protect_free(void *in_ptr);
void slim_std_memory_protect_block(void *in_addr, slim_int in_len, slim_bool in_can_readwrite);
static void slim_std_memory_lock_block(void *in_addr, slim_int in_incr);
#endif /* SLIM_CONFIG_MEMORY_PROTECT_DEBUG */

/* function */

static void
slim_std_memory_init_heap(void *in_addr, slim_int in_len)
{
	slim_byte *p, *q;
	slim_int heap_blocks, map_blocks, first_block, i;

	SLIM_ENTER(slim_std_memory_init_heap);

	/* makes parameters page-aligned */
	p = in_addr;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapBase) = SLIM_ROUNDUP_A_P2(p, SLIM_MEMORY_BSIZE);
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapBreak) = SLIM_ROUNDDOWN_A_P2(p + in_len, SLIM_MEMORY_BSIZE);

	/* initialize activity map */
	p = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapBase);
	q = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapBreak);
	heap_blocks = (q - p) >> SLIM_MEMORY_BLOG;
	map_blocks = SLIM_ROUNDUP_P2((heap_blocks + 1) * sizeof(TMemBlock), SLIM_MEMORY_BSIZE) >> SLIM_MEMORY_BLOG;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap) = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapBase);
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)++;	/* gSlim_MemoryHeapMap[-1] is sentinel */
	first_block = map_blocks;
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
	slim_std_memory_protect_block(SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapBase), SLIM_MEMORY_BSIZE * map_blocks, slim_true);
#endif
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[-1].uFree.fType = -1;
#endif
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[-1].uFree.fSize = 0;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[-1].uFree.fNext = first_block;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[-1].uFree.fPrev = first_block;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[0].uAllocBlock.fType = 0;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[0].uAllocBlock.fSize = (slim_short)map_blocks;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[0].uAllocBlock.fLockCount = 1;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[0].uAllocBlock.fFrom = SLIM_MEMORY_FROM_HEADER;
#endif
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[first_block].uFree.fType = -1;
#endif
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryRemainingBlocks) =
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[first_block].uFree.fSize = (slim_short)(heap_blocks - map_blocks);
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[first_block].uFree.fNext = -1;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[first_block].uFree.fPrev = -1;
	for (i = 0; i < SLIM_MEMORY_BLOG; i++){
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFragBlk)[i] = -1;
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryCurFragBlk)[i] = -1;
	}
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryBlocks) = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryRemainingBlocks);
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryLocateCount) = 0;
#endif

#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_INITHEAP,
				SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapBase),
				(slim_byte *)SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapBase) + (map_blocks << SLIM_MEMORY_BLOG),
				heap_blocks, SLIM_MEMORY_BSIZE, SLIM_MEMORY_FROM_HEADER);
#endif
	SLIM_DP(("Memory manager starts up."));
	SLIM_DP(("Given memory area [%08X--%08X] is rounded to [%08X--%08X] (%d blocks of %d bytes)", in_addr,
		(slim_byte *)in_addr + in_len, SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapBase),
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapBreak), heap_blocks, SLIM_MEMORY_BSIZE));
	SLIM_DP(("First %d blocks (%d bytes; %d.%02d %%) are used to manage memory allocation.",
		map_blocks, map_blocks << SLIM_MEMORY_BLOG,
		map_blocks * 100 / heap_blocks, map_blocks * 10000 / heap_blocks % 100));
	SLIM_DP(("%d K bytes free.", ((heap_blocks - map_blocks) << SLIM_MEMORY_BLOG) / 1024));
}

static void *
slim_std_memory_alloc_block(slim_int in_bytes, slim_int in_flag)
{
	slim_int want_blocks, found_blocks, block, block2, log2;
	TMemBlock *mp, *mp2, *frag_block_mp;
	slim_short free_frag_off;
#ifdef SLIM_MEMORY_USEFRAGSPEC
	TMemFragSpec *mspec;
#endif
	slim_byte *p;
	slim_bool is_compact = (in_flag & SLIM_MEMORY_DONOT_COMPACTION);

	SLIM_ENTER(slim_std_memory_alloc_block);

	/* for debug, random alloc failure */
	if (slim_std_memory_debug_is_alloc_failure() && !is_compact)
		return slim_nil;
	
	/* The algolithm of this allocater cannot handle the request of block whose size is zero */
	if (in_bytes < 0){
		return slim_nil;
	} else if (in_bytes == 0) {
		in_bytes = 1;
	}

	/* determine the request is for block or fragment */
	if (in_bytes + SLIM_MEMORY_FRAGSPEC_SIZE > SLIM_MEMORY_BSIZE / 2){
		/* normal block request */
		want_blocks = SLIM_HOWMANY(in_bytes, SLIM_MEMORY_BSIZE);
		if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryRemainingBlocks) < want_blocks) {
			SLIM_DP(("Skip unnecessary compaction (remain = %d, required = %d)",
					 SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryRemainingBlocks), want_blocks));
			return slim_nil;
		}
		/* suppose only normal block can be compacted, fragment block cannot be compacted */
	retry_after_compaction:
		if (in_flag & SLIM_MEMORY_HIGH){
			/* search around free block from higher address to lower */
			block = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[-1].uFree.fPrev;
			while (block != -1){
				mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block];
				found_blocks = mp->uFree.fSize;
				if (found_blocks >= want_blocks){
					/* found */
					/* divide the free block into an allocated block and a new (smaller) free block */
					if (found_blocks == want_blocks){
						goto fit_block_allocate_success;
					}else{
						/* make the former half of the block a new free block (just adjust size) */
						mp->uFree.fSize = (slim_short)(found_blocks - want_blocks);
						block += mp->uFree.fSize;
						mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block];
						/* no need to update search index */
						goto block_allocate_success;
					}
				}
				block = mp->uFree.fPrev;
			}
			/* not found, go though */
		}else{
			/* search around free block from lower address to higher */
			block = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[-1].uFree.fNext;
			while (block != -1){
				mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block];
				found_blocks = mp->uFree.fSize;
				if (found_blocks >= want_blocks){
					/* found */
					/* divide the free block into an allocated block and a new (smaller) free block */
					if (found_blocks == want_blocks){
						goto fit_block_allocate_success;
					}else{
						/* make the latter half of the block a new free block and update the free list */
						block2 = block + want_blocks;
						mp2 = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block2];
#ifdef SLIM_CONFIG_MEMORY_DEBUG
						mp2->uFree.fType = -1;
#endif
						mp2->uFree.fSize = (slim_short)(found_blocks - want_blocks);
						mp2->uFree.fNext = mp->uFree.fNext;
						mp2->uFree.fPrev = mp->uFree.fPrev;
						SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[mp->uFree.fPrev].uFree.fNext = block2;
						SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[mp->uFree.fNext].uFree.fPrev = block2;
						goto block_allocate_success;
					}
				}
				block = mp->uFree.fNext;
			}
			/* not found, go though */
		}
		/* try to compact memory, if memory is not compact */
		if (is_compact)
			return slim_nil;
		is_compact = slim_true;
 		slim_std_memory_compact();
		goto retry_after_compaction;
		
	fit_block_allocate_success:
		/* no need to divide, just delete the block from the free list */
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[mp->uFree.fPrev].uFree.fNext = mp->uFree.fNext;
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[mp->uFree.fNext].uFree.fPrev = mp->uFree.fPrev;
	block_allocate_success:
		/* update allocated block information */
		mp->uAllocBlock.fType = 0;
		mp->uAllocBlock.fSize = (slim_short)want_blocks;
		mp->uAllocBlock.fLockCount = 0;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
		mp->uAllocBlock.fFrom = SLIM_FROM_ANON;
#endif
		/* information for compaction */
		mp += want_blocks - 1;
		mp->uAllocBlock.fType = 0;
		mp->uAllocBlock.fSize = (slim_short)want_blocks;
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryRemainingBlocks) -= want_blocks;
		return SLIM_MEMORY_B2A(block);
		
	}else{
		/* fragment request */
		slim_int frag_block_num, frag_size;
		slim_byte *frag_block;
		/* make space for memory specification */
		in_bytes += SLIM_MEMORY_FRAGSPEC_SIZE;
		/* and a fragment must be larger than the size of the structure TMemFragList */
		if (in_bytes < SLIM_MAX(sizeof(TMemFragList), SLIM_CONFIG_CC_STRUCTALIGN))
			in_bytes = SLIM_MAX(sizeof(TMemFragList), SLIM_CONFIG_CC_STRUCTALIGN);
		log2 = 1;
		in_bytes--;
		while ((in_bytes >>= 1) != 0)
			log2++;
		frag_size = 1 << log2;
		/* check if the requested size of fragement is linked in the corresponding free fragment list */
		frag_block_num = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryCurFragBlk)[log2];
		while (frag_block_num >= 0) {
			frag_block_mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[frag_block_num];
			frag_block = SLIM_MEMORY_B2A(frag_block_num);
			SLIM_ASSERT(frag_block_mp->uAllocBlock.fType == log2);
			/* there may be free space to be split into flagments */
			free_frag_off = frag_block_mp->uAllocFrag.fToBeSplit;
			if (free_frag_off >= 0) {
				SLIM_ASSERT((free_frag_off & (frag_size - 1)) == 0);
				frag_block += free_frag_off;
				if (free_frag_off + frag_size < SLIM_MEMORY_BSIZE) {
					frag_block_mp->uAllocFrag.fToBeSplit = (slim_short)(free_frag_off + frag_size);
				} else {
					frag_block_mp->uAllocFrag.fToBeSplit = -1;
				}
				goto alloc_frag;
			}
			/* there may be free fragment list entries */
			free_frag_off = frag_block_mp->uAllocFrag.fFreeList;
			if (free_frag_off >=0) {
				SLIM_ASSERT((free_frag_off & (frag_size - 1)) == 0);
				frag_block += free_frag_off;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
				SLIM_ASSERT(((TMemFragList*)frag_block)->fFragType == SLIM_MEMORY_FRAGTYPE_FREE);
#endif
				SLIM_ASSERT(((TMemFragList*)frag_block)->fNext < 0 ||
						    (((TMemFragList*)frag_block)->fNext & (frag_size - 1)) == 0);
				frag_block_mp->uAllocFrag.fFreeList = ((TMemFragList*)frag_block)->fNext;
				goto alloc_frag;
			}
			/* no free fragment available, go on next block */
			frag_block_num= frag_block_mp->uAllocFrag.fNext;
			continue;
			
		alloc_frag:
			/* a free fragment is found */
			SLIM_ASSERT(frag_block_mp->uAllocFrag.fFree != 0);
			frag_block_mp->uAllocFrag.fFree--;
#ifdef SLIM_MEMORY_USEFRAGSPEC
			mspec = (TMemFragSpec *)frag_block;
			mspec->fLockCount = 0;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
			mspec->fFrom = SLIM_FROM_ANON;
#endif
#endif
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryCurFragBlk)[log2] = frag_block_num;
			return (slim_byte *)frag_block + SLIM_MEMORY_FRAGSPEC_SIZE;
		}
		/* no free fragment is found */
		/* allocate a new block of one page */
#if defined(SLIM_CONFIG_LOOM) && defined(SII_CONFIG_USE_SLIMMEMORY)
		p = slim_std_memory_alloc_block(SLIM_MEMORY_BSIZE, in_flag & SLIM_MEMORY_HIGH);
#else
		p = slim_std_memory_alloc_block(SLIM_MEMORY_BSIZE, SLIM_MEMORY_HIGH);
#endif
		if (p == slim_nil)
			return slim_nil;
		/* chain new fragment block to fragment block list, bigger block number first */
		block = SLIM_MEMORY_A2B(p);
		mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block];
		frag_block_num = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFragBlk)[log2];
		if (block > frag_block_num) {
			/* this block is the first fragment block. if there is no fragment block, frag_block_num == -1 */
			mp->uAllocFrag.fNext = frag_block_num;
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFragBlk)[log2] = block;
		} else {
			/* insert into the fragment block list */
			while (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[frag_block_num].uAllocFrag.fNext > block) {
				frag_block_num = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[frag_block_num].uAllocFrag.fNext;
			}
			mp->uAllocFrag.fNext = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[frag_block_num].uAllocFrag.fNext;
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[frag_block_num].uAllocFrag.fNext = block;
		}
		
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryCurFragBlk)[log2] = block;
		/* mark as free space to be split */
		mp->uAllocFrag.fToBeSplit = (slim_short)frag_size;
		mp->uAllocFrag.fFreeList = -1;
		mp->uAllocFrag.fType = (slim_short)log2;
		mp->uAllocFrag.fFree = (slim_short)((SLIM_MEMORY_BSIZE >> log2) - 1);
#ifdef SLIM_MEMORY_USEFRAGSPEC
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
		slim_std_memory_protect_block(p, SLIM_MEMORY_BSIZE, slim_true);
#endif
		mspec = (TMemFragSpec *)p;
		mspec->fLockCount = 0;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
		mspec->fFrom = SLIM_FROM_ANON;
#endif
#endif
		return p + SLIM_MEMORY_FRAGSPEC_SIZE;
	}
}

static void
slim_std_memory_free_block(void *in_addr ,slim_bool in_purge)
{
	slim_int block, type, i, next_block;
	TMemBlock *mp;
	TMemFragList *frag;
	
	SLIM_ENTER(slim_std_memory_free_block);

	/* free-ing nil poinetr has no effect */
	if (in_addr == slim_nil)
		return;

	/* determine block and type */
	block = SLIM_MEMORY_A2B(in_addr);
	mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block];
	type = mp->uAllocBlock.fType;

	if (type == 0){
		/* free normal block */
		/* free-ing the block or the fragment being locked for safety */
		SLIM_ASSERT(mp->uAllocBlock.fLockCount == 0);
		/* search the previous free block,
		   to which freed block(s) can be jointed,
		   or after which freed block(s) can be inserted */
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryRemainingBlocks) += mp->uAllocBlock.fSize;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
		mp->uFree.fType = -1;
#endif
		i = -1;
		while (next_block = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[i].uFree.fNext, (next_block < block && 0 <= next_block)) {
			i = next_block;
		}
		/* return the block to the free list */
		if (i + SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[i].uFree.fSize == block){
			/* the previous free block is immediately previous. concatenate them */
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[i].uFree.fSize =
				(slim_short)(SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[i].uFree.fSize + mp->uAllocBlock.fSize);
			block = i;
			mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block];
		}else{
			/* just insert the block into the free list */
			mp->uFree.fSize = mp->uAllocBlock.fSize;
			mp->uFree.fPrev = i;
			mp->uFree.fNext = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[i].uFree.fNext;
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[i].uFree.fNext = block;
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[mp->uFree.fNext].uFree.fPrev = block;
		}
		if (block + mp->uFree.fSize == mp->uFree.fNext){
			/* the next free block is immediately next. concatenate them */
			mp->uFree.fSize = (slim_short)(mp->uFree.fSize + SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[mp->uFree.fNext].uFree.fSize);
			mp->uFree.fNext = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[mp->uFree.fNext].uFree.fNext;
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[mp->uFree.fNext].uFree.fPrev = block;
		}
#ifdef SLIM_CONFIG_MEMORY_DEBUG 
		if (in_purge) 
			slim_memset(in_addr, SLIM_MEMORY_PURGEBYTE, SLIM_MEMORY_BSIZE);
#endif	
	}else{
		/* free fragment */
		frag = (TMemFragList *)((slim_byte *)in_addr - SLIM_MEMORY_FRAGSPEC_SIZE);
#ifdef SLIM_MEMORY_USEFRAGSPEC
		SLIM_ASSERT(((TMemFragSpec *)frag)->fLockCount == 0);
#endif
#ifdef SLIM_CONFIG_MEMORY_DEBUG
		if (in_purge) 
			slim_memset(frag, SLIM_MEMORY_PURGEBYTE, (1 << type));
#ifdef SLIM_MEMORY_USEFRAGSPEC
		((TMemFragSpec *)frag)->fFrom = SLIM_MEMORY_FROM_FREED;
#endif
#endif
		/* check this fragment is the last used fragment or not */
		mp->uAllocFrag.fFree++;
		if (mp->uAllocFrag.fFree == (SLIM_MEMORY_BSIZE >> type)) {
			slim_int frag_block, next_frag_block;
			frag_block = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFragBlk)[type];
			if (frag_block == block) {
				/* all the fragments in the block are free. free the block */
				SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFragBlk)[type] = mp->uAllocFrag.fNext;
			} else {
				/* remove the fragments from the fragment block list */
				for (;;) {
					SLIM_ASSERT(frag_block >= 0);
					next_frag_block = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[frag_block].uAllocFrag.fNext;
					if (next_frag_block == block)
						break;
					frag_block = next_frag_block;
				}
				SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[frag_block].uAllocFrag.fNext = mp->uAllocFrag.fNext;
			}
			/* make the block to the normal allocated block to call slim_std_memory_free_block() */
			mp->uAllocBlock.fType = 0;
			mp->uAllocBlock.fSize = 1;
			mp->uAllocBlock.fLockCount = 0;
			slim_std_memory_free_block(SLIM_MEMORY_B2A(block), slim_true);
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryCurFragBlk)[type] = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFragBlk)[type];
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
			slim_std_memory_protect_block(SLIM_MEMORY_B2A(block), SLIM_MEMORY_BSIZE, slim_false);
#endif
		} else {
			/* there are some used fragment, maintain free list */
			SLIM_ASSERT(mp->uAllocFrag.fFreeList < 0 ||
						(mp->uAllocFrag.fFreeList & ((1 << type) - 1)) == 0);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
			frag->fFragType = (slim_half)SLIM_MEMORY_FRAGTYPE_FREE;
#endif
			frag->fNext = mp->uAllocFrag.fFreeList;
			mp->uAllocFrag.fFreeList = (slim_short)(SLIM_POSITIVE_MOD_P2(frag, SLIM_MEMORY_BSIZE));
			SLIM_ASSERT((mp->uAllocFrag.fFreeList & ((1 << type) - 1)) == 0);
			if (block > SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryCurFragBlk)[type])
				SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryCurFragBlk)[type] = block;
		}
	}
}

/* helper funtion of slim_std_memory_realloc_block() */
static void
slim_std_memory_restore_block(slim_int in_block, slim_int in_blocks)
{
	TMemBlock *mp;
	slim_int i, forw_size, back_size, prev_free, next_free;

	/* find free block which contan block to be restored */
	i = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[-1].uFree.fNext; SLIM_ASSERT(i <= in_block);
	while (i + SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[i].uFree.fSize <= in_block)
		i = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[i].uFree.fNext;
	SLIM_ASSERT(i <= in_block);
	mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[i];
	forw_size = in_block - i;
	back_size = mp->uFree.fSize - forw_size - in_blocks;
	next_free = mp->uFree.fNext;
	/*
	  block may be concatinated surrounding free blocks, restore it.
	  <------------------ free block --------------->
	  i              in_block
	  <- forw_size -><-- in_blocks --><- back_size ->
	  |--------------XXXXXXXXXXXXXXXXX--------------|
	*/
	if (forw_size > 0) {
		/* restore forward free blocks */
		mp->uFree.fSize = (slim_short)forw_size;
		mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[in_block];
		prev_free = i;
	}else{
		/* there is no free blocks before in_block */
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[mp->uFree.fPrev].uFree.fNext = next_free;
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[mp->uFree.fNext].uFree.fPrev = prev_free = mp->uFree.fPrev;
	}
	mp->uAllocBlock.fType = 0;
	mp->uAllocBlock.fSize = (slim_short)in_blocks;
	mp->uAllocBlock.fLockCount = 0;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	mp->uAllocBlock.fFrom = SLIM_FROM_ANON;
#endif
	/* update compact hint */
	mp += in_blocks - 1;
	mp->uAllocBlock.fType = 0;
	mp->uAllocBlock.fSize = (slim_short)in_blocks;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryRemainingBlocks) -= in_blocks;
	if (back_size > 0){
		/* chain as free block */
		i = in_block + in_blocks;
		mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[i];
#ifdef SLIM_CONFIG_MEMORY_DEBUG
		mp->uFree.fType = -1;
#endif
		mp->uFree.fSize = (slim_short)back_size;
		mp->uFree.fNext = next_free;
		mp->uFree.fPrev = prev_free;
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[prev_free].uFree.fNext =
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[next_free].uFree.fPrev = i;
	}
}

static void *
slim_std_memory_realloc_block(void *in_addr, slim_int in_bytes, slim_int in_flag)
{
	slim_int block, type, want_blocks, bytes_save;
	TMemBlock *mp;
	void *p;
#ifdef SLIM_MEMORY_USEFRAGSPEC
	TMemFragSpec *mspec;
#endif

	SLIM_ENTER(slim_std_memory_realloc_block);

	/* do not comact, because realloc_block use free and restore, which does not handle compaction */
	in_flag |= SLIM_MEMORY_DONOT_COMPACTION;

	/* special case */
	if (in_bytes < 0) {
		return slim_nil;
	} else if (in_addr == slim_nil) {
		return slim_std_memory_alloc_block(in_bytes, in_flag);
	}
	
	/* determine block and type */
	block = SLIM_MEMORY_A2B(in_addr);
	mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block];
	type = mp->uAllocBlock.fType;

	if (type == 0){
		/* normal block */
		if (in_bytes + SLIM_MEMORY_FRAGSPEC_SIZE <= SLIM_MEMORY_BSIZE / 2){
			if (mp->uAllocBlock.fLockCount > 0){
				SLIM_ASSERT(mp->uAllocBlock.fLockCount == 0);
				return slim_nil;
			}
			/* reallocate to a fragment */
			p = slim_std_memory_alloc_block(in_bytes, in_flag);
			if (p){
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
				slim_std_memory_lock_block(p, 1);
				slim_std_memory_lock_block(in_addr, 1);
#endif
				slim_memcpy(p, in_addr, in_bytes);
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
				slim_std_memory_lock_block(p, -1);
				slim_std_memory_lock_block(in_addr, -1);
#endif
				slim_std_memory_free_block(in_addr, slim_true);
				return p;
			}else{
				return in_addr;
			}
		}
		/* reallocate to a normal block */
		want_blocks = SLIM_HOWMANY(in_bytes, SLIM_MEMORY_BSIZE);
		if (want_blocks < mp->uAllocBlock.fSize){
			/* reallocate to a smaller block */
			/* divide the block into two allocated blocks and free the latter */
			slim_int size = mp->uAllocBlock.fSize - want_blocks;
			/* update size and compact hint */
			if (mp->uAllocBlock.fLockCount > 0) {
				SLIM_ASSERT(mp->uAllocBlock.fLockCount == 0);
				return slim_nil;
			} 
			mp->uAllocBlock.fType = 0;
			mp->uAllocBlock.fSize = (slim_short)want_blocks;
			mp += want_blocks - 1;
			mp->uAllocBlock.fType = 0;
			mp->uAllocBlock.fSize = (slim_short)want_blocks;
			/* free remain block */
			mp ++;
			mp->uAllocBlock.fType = 0;
			mp->uAllocBlock.fSize = (slim_short)size;
			mp->uAllocBlock.fLockCount = 0;
			slim_std_memory_free_block(SLIM_MEMORY_B2A(block + want_blocks), slim_true);
			return in_addr;
		}else if (want_blocks > mp->uAllocBlock.fSize){
			/* reallocate to a larger block */
			if (mp->uAllocBlock.fLockCount > 0){
				SLIM_ASSERT(mp->uAllocBlock.fLockCount == 0);
				return slim_nil;
			}
			bytes_save = mp->uAllocBlock.fSize << SLIM_MEMORY_BLOG;
			/* free and allocate */
			slim_std_memory_free_block(in_addr, slim_false);
			p = slim_std_memory_alloc_block(in_bytes, in_flag);
			if (p == slim_nil){
				slim_std_memory_restore_block(block, bytes_save >> SLIM_MEMORY_BLOG);
				return slim_nil;
			}
			if (p != in_addr) {
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
				slim_std_memory_lock_block(p, 1);
				slim_std_memory_protect_block(in_addr, bytes_save, slim_true);
#endif
				slim_memmove(p, in_addr, bytes_save);
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
				slim_std_memory_lock_block(p, -1);
#endif
			}
			return p;
		}else{
			/* as is */
			return in_addr;
		}
	}else{
		/* fragment */
		if ((1 << (type - 1)) < in_bytes + SLIM_MEMORY_FRAGSPEC_SIZE &&
								in_bytes + SLIM_MEMORY_FRAGSPEC_SIZE <= (1 << type)){
			/* new fragment is the same size. let it be */
			return in_addr;
		}else{
			/* new fragment has a different size. free and alloc */
#ifdef SLIM_MEMORY_USEFRAGSPEC
			mspec = (TMemFragSpec *)((slim_byte *)in_addr - SLIM_MEMORY_FRAGSPEC_SIZE);
			if (mspec->fLockCount > 0){
				SLIM_ASSERT(mspec->fLockCount == 0);
				return slim_nil;
			}
#endif
			p = slim_std_memory_alloc_block(in_bytes, in_flag);
			if (p){
				bytes_save = (1 << type) - SLIM_MEMORY_FRAGSPEC_SIZE;
				if (in_bytes > bytes_save)
					in_bytes = bytes_save;
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
				slim_std_memory_lock_block(p, 1);
				slim_std_memory_lock_block(in_addr, 1);
#endif
				slim_memcpy(p, in_addr, in_bytes);
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
				slim_std_memory_lock_block(p, -1);
				slim_std_memory_lock_block(in_addr, -1);
#endif
				slim_std_memory_free_block(in_addr, slim_true);
				return p;
			}else{
				if ((1 << type) < in_bytes + SLIM_MEMORY_FRAGSPEC_SIZE)
					return slim_nil;
				else
					return in_addr;
			}
		}
	}
}

static slim_int
slim_std_memory_block_size(void *in_addr)
{
	slim_int block, type;
	TMemBlock *mp;

	SLIM_ENTER(slim_std_memory_block_size);

	/* determine block and type */
	block = SLIM_MEMORY_A2B(in_addr);
	mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block];
	type = mp->uAllocBlock.fType;

	/* calculate block size */
	if (type == 0)
		return mp->uAllocBlock.fSize << SLIM_MEMORY_BLOG;
	else
		return (1 << type) - SLIM_MEMORY_FRAGSPEC_SIZE;
}

static void
slim_std_memory_lock_block(void *in_addr, slim_int in_incr)
{
	slim_int block, type;
	TMemBlock *mp;
#ifdef SLIM_MEMORY_USEFRAGSPEC
	TMemFragSpec *mspec;
#endif

	SLIM_ENTER(slim_std_memory_lock_block);

	/* determine block and type */
	block = SLIM_MEMORY_A2B(in_addr);
	mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block];
	type = mp->uAllocBlock.fType;

	/* increment lock count */
	SLIM_ASSERT(type >= 0);		/* Don't lock free block */
	if (type == 0){
		mp->uAllocBlock.fLockCount += in_incr;
		SLIM_ASSERT(mp->uAllocBlock.fLockCount >= 0);
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
		if (in_incr > 0 && mp->uAllocBlock.fLockCount == in_incr) {
			slim_std_memory_protect_block(SLIM_ROUNDDOWN_A_P2(in_addr, SLIM_MEMORY_BSIZE), mp->uAllocBlock.fSize * SLIM_MEMORY_BSIZE, slim_true);
		} else if (mp->uAllocBlock.fLockCount == 0) {
			slim_std_memory_protect_block(SLIM_ROUNDDOWN_A_P2(in_addr, SLIM_MEMORY_BSIZE), mp->uAllocBlock.fSize * SLIM_MEMORY_BSIZE, slim_false);
		}
#endif
	}
#ifdef SLIM_MEMORY_USEFRAGSPEC
	else{
		mspec = (TMemFragSpec *)((slim_byte *)in_addr - SLIM_MEMORY_FRAGSPEC_SIZE);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
		SLIM_ASSERT(mspec->fFrom != SLIM_MEMORY_FROM_FREED); /* Freed fragment */
#endif
		mspec->fLockCount += in_incr;
		SLIM_ASSERT(mspec->fLockCount >= 0);
	}
#endif
}

static void
slim_std_memory_block_set_mptr(void *in_addr, void **in_mptr)
{
	slim_int block, type;
	TMemBlock *mp;

	SLIM_ENTER(slim_std_memory_block_set_mptr);

	/* determine block and type */
	block = SLIM_MEMORY_A2B(in_addr);
	mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block];
	type = mp->uAllocBlock.fType;

	/* set master pointer reverse link */
	if (type == 0)
		mp->uAllocBlock.fMasterPtr = in_mptr;
}

#ifdef SLIM_CONFIG_MEMORY_DEBUG
slim_word
slim_std_memory_block_from(void *in_addr)
{
	slim_int block, type;
	TMemBlock *mp;

	SLIM_ENTER(slim_std_memory_block_from);

	/* determine block and type */
	block = SLIM_MEMORY_A2B(in_addr);
	mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block];
	type = mp->uAllocBlock.fType;

	/* calculate block size */
	if (type == 0)
		return mp->uAllocBlock.fFrom;
	else
		return ((TMemFragSpec *)((slim_byte *)in_addr - SLIM_MEMORY_FRAGSPEC_SIZE))->fFrom;
}

void
slim_std_memory_block_set_from(void *in_addr, slim_word in_from)
{
	slim_int block, type;
	TMemBlock *mp;

	SLIM_ENTER(slim_std_memory_block_set_from);

	/* determine block and type */
	block = SLIM_MEMORY_A2B(in_addr);
	mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block];
	type = mp->uAllocBlock.fType;

	/* calculate block size */
	if (type == 0)
		mp->uAllocBlock.fFrom = in_from;
	else
		((TMemFragSpec *)((slim_byte *)in_addr - SLIM_MEMORY_FRAGSPEC_SIZE))->fFrom = in_from;
}
#endif

static TMasterPtrBlk *
slim_std_memory_alloc_mptrblk(void)
{
	TMasterPtrBlk *mptrblk;

	SLIM_ENTER(slim_std_memory_alloc_mptrblk);

	mptrblk = slim_std_memory_alloc_block(SLIM_MEMORY_BSIZE, SLIM_MEMORY_HIGH);
	if (mptrblk == slim_nil){
		return slim_nil;
	}
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_std_memory_block_set_from(mptrblk, SLIM_MEMORY_FROM_MPTR);
#endif
	slim_std_memory_lock_block(mptrblk, 1);
	slim_memset(mptrblk, 0, SLIM_MEMORY_BSIZE);
	mptrblk->fFree = (slim_short)SLIM_MEMORY_MPTRS_PER_BLK;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCMPTRBLK, mptrblk, mptrblk, SLIM_MEMORY_BSIZE, SLIM_MEMORY_BSIZE,
				SLIM_MEMORY_FROM_MPTR);
#endif
	return mptrblk;
}

static void
slim_std_memory_init_mptr(void)
{
	TMasterPtrBlk *mptrblk, *mptrblk_prev;
	slim_int i;

	SLIM_ENTER(slim_std_memory_init_mptr);

	mptrblk = slim_std_memory_alloc_mptrblk(); SLIM_ASSERT(mptrblk);
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryMPtrBlk) = mptrblk;
	mptrblk_prev = mptrblk;
	for (i = 1; i < SLIM_MEMORY_DEF_MPTRBLKS; i++){
		mptrblk = slim_std_memory_alloc_mptrblk();
		mptrblk_prev->fNext = (slim_short)SLIM_MEMORY_A2B(mptrblk);
		mptrblk_prev = mptrblk;
	}
	mptrblk->fNext = -1;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryPersistMPtrBound) = SLIM_MEMORY_A2B(mptrblk);
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryCurMPtrBlk) = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryMPtrBlk);
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryMPtrIndex) = 0;

#if defined(SLIM_CONFIG_LOOM) && defined(SII_CONFIG_USE_SLIMMEMORY)
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_SIIAllocCount) = 0;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_SIIReallocCount) = 0;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_SIIFreeCount) = 0;
#endif /* end SLIM_CONFIG_LOOM && SII_CONFIG_USE_SLIMMEMORY */
}

static void **
slim_std_memory_alloc_mptr_entry(void)
{
	TMasterPtrBlk *mptrblk, *insert;
	slim_int i;
	void **p;

	SLIM_ENTER(slim_std_memory_alloc_mptr_entry);

again:
	mptrblk = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryCurMPtrBlk);
	for (;;){
		if (mptrblk->fFree > 0){
			for (i = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryMPtrIndex), p = &mptrblk->fMasterPtr[i]; i < SLIM_MEMORY_MPTRS_PER_BLK; i++, p++)
				if (*p == slim_nil)
					goto found;
			for (i = 0, p = &mptrblk->fMasterPtr[i]; i < SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryMPtrIndex); i++, p++)
				if (*p == slim_nil)
					goto found;
			/* never reaches here */
			SLIM_ASSERT(slim_false);
found:
			mptrblk->fFree--;
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryCurMPtrBlk) = mptrblk;
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryMPtrIndex) = i + 1;
			return p;
		}
		if (mptrblk->fNext < 0)
			break;
		mptrblk = SLIM_MEMORY_B2A(mptrblk->fNext);
	}
	mptrblk = slim_std_memory_alloc_mptrblk();
	if (mptrblk == slim_nil)
		return slim_nil;
	i = SLIM_MEMORY_A2B(mptrblk);
	/* insert new mptrblk, heigher block first */
	insert = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryMPtrBlk);
	while (insert->fNext > i)
		insert = SLIM_MEMORY_B2A(insert->fNext);
	mptrblk->fNext = insert->fNext;
	insert->fNext = (slim_short)i;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryCurMPtrBlk) = mptrblk;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryMPtrIndex) = 0;
	goto again;
}

static void
slim_std_memory_free_mptr_entry(void **in_mptr)
{
	TMasterPtrBlk *mptrblk, *prev;

	SLIM_ENTER(slim_std_memory_free_mptr_entry);

	mptrblk = SLIM_MEMORY_MPTRBLK(in_mptr);
	*in_mptr = slim_nil;
	mptrblk->fFree++;
	if (mptrblk->fFree != SLIM_MEMORY_MPTRS_PER_BLK
		|| SLIM_MEMORY_A2B(mptrblk) >= SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryPersistMPtrBound)){
		/* reuse higher master pointer block */
		if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryCurMPtrBlk) < mptrblk) {
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryCurMPtrBlk) = mptrblk;
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryMPtrIndex) = in_mptr - &mptrblk->fMasterPtr[0];
		}
	}else{
		prev = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryMPtrBlk);
		while (prev->fNext != SLIM_MEMORY_A2B(mptrblk))
			prev = SLIM_MEMORY_B2A(prev->fNext);
		prev->fNext = mptrblk->fNext;
		slim_std_memory_lock_block(mptrblk, -1);
		slim_std_memory_free_block(mptrblk, slim_true);
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryCurMPtrBlk) = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryMPtrBlk);
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryMPtrIndex) = 0;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
		if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
					SLIM_MEMORY_DEBUGNOTIFY_FREEMPTRBLK, mptrblk, mptrblk, 0, 0, 0);
#endif
	}
}

static slim_bool
slim_std_memory_invoke_new_handler(slim_int in_size)
{
	slim_int i;
	slim_bool result = slim_false;

	/* to avoid re-enter to memory manager (new handler may free memory to recover) */
	slim_std_memory_mutex_unlock();
	for (i = 0; i < SLIM_STD_MEMORY_MAX_NEW_HANDLERS; i++) {
		/* Ugh!: check task ID */
		if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdCallbackTable)[i].fProc) {
			if ((*SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdCallbackTable)[i].fProc)(
				SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdCallbackTable)[i].fArg, 
				in_size)
			) {
				result = slim_true;
				break;
			}
		}
	}
	slim_std_memory_mutex_lock();
	return result;
}

static slim_handle
slim_std_handle_alloc_x(slim_int in_size, slim_bool in_clear)
{
	void **h, *p;

	SLIM_ENTER(slim_std_handle_alloc_x);
	
 retry:
	h = slim_std_memory_alloc_mptr_entry();
	if (h == slim_nil) {
		if (slim_std_memory_invoke_new_handler(in_size))
			goto retry;
		return slim_nil;
	}
	p = slim_std_memory_alloc_block(in_size, SLIM_FLAG_NONE);
	if (p == slim_nil){
		slim_std_memory_free_mptr_entry(h);
		if (slim_std_memory_invoke_new_handler(in_size))
			goto retry;
		return slim_nil;
	}
	slim_std_memory_block_set_mptr(p, h);
	if (in_clear) {
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
		slim_std_memory_lock_block(p, 1);
#endif
		slim_memset(p, 0, in_size);
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
		slim_std_memory_lock_block(p, -1);
#endif
	}
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_std_memory_block_set_from(p, SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom));
#endif
	*h = p;
	return (slim_handle)h;
}

static slim_handle
slim_std_handle_sparealloc_x(slim_int in_size, slim_int in_spare_blocks, slim_bool in_clear)
{
	void **h, *p;

	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryRemainingBlocks) < in_spare_blocks)
		return slim_nil;
	h = slim_std_memory_alloc_mptr_entry();
	if (h == slim_nil)
		return slim_nil;
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryRemainingBlocks) < in_spare_blocks){
		slim_std_memory_free_mptr_entry(h);
		return slim_nil;
	}
	p = slim_std_memory_alloc_block(in_size, SLIM_FLAG_NONE);
	if (p == slim_nil){
		slim_std_memory_free_mptr_entry(h);
		return slim_nil;
	}
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryRemainingBlocks) < in_spare_blocks){
		slim_std_memory_free_mptr_entry(h);
		slim_std_memory_free_block(p, slim_true);
		return slim_nil;
	}
	slim_std_memory_block_set_mptr(p, h);
	if (in_clear){
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
		slim_std_memory_lock_block(p, 1);
#endif
		slim_memset(p, 0, in_size);
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
		slim_std_memory_lock_block(p, -1);
#endif
	}
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_std_memory_block_set_from(p, SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom));
#endif
	*h = p;
	return (slim_handle)h;
}

#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
static void
slim_std_memory_check_overwrite(void *in_addr, slim_bool in_write)
{
	slim_int block, bytes, i, type;
	slim_byte *check_content;
	TMemBlock *mp;
	
	block = SLIM_MEMORY_A2B(in_addr);
	mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block];
	type = mp->uAllocBlock.fType;
	bytes = (type > 0) ? 1 << type : mp->uAllocBlock.fSize << SLIM_MEMORY_BLOG;

	check_content = in_addr;
	for (i = 0; i < SLIM_MEMORY_CHECKOW_SIZE; i++) {
		if (in_write)
			check_content[i] = SLIM_MEMORY_CHECKOW;
		else 
			SLIM_ASSERT(check_content[i] == SLIM_MEMORY_CHECKOW);
		
	}
	in_addr = (slim_byte *)in_addr + bytes - SLIM_MEMORY_CHECKOW_BYTES;
	check_content = (type > 0) ? (slim_byte *)in_addr - SLIM_MEMORY_FRAGSPEC_SIZE : (slim_byte *)in_addr;
	for (i = 0; i < SLIM_MEMORY_CHECKOW_SIZE; i++) {
		if (in_write)
			check_content[i] = SLIM_MEMORY_CHECKOW;
		else
			SLIM_ASSERT(check_content[i] == SLIM_MEMORY_CHECKOW);
	}
}
#else
#define	slim_std_memory_check_overwrite(in_addr, in_write)	{}
#endif

/* Private API */

#ifdef SLIM_CONFIG_POINTER_MEMNODE
void *
slim_std_memory_heap_base(void)
{
	return SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapBase);
}
#endif

/* API */

SLIM_API slim_bool
slim_std_memory_initialize(void *in_start, slim_int in_len)
{
	SLIM_ENTER(slim_std_memory_initialize);

#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
	in_start = slim_std_memory_protect_alloc(in_len);
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryProtectBase) = in_start;
#endif
	slim_std_memory_init_heap(in_start, in_len);
	slim_std_memory_init_mptr();
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_DisableCompaction) = slim_false;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) = 0;
#endif
	slim_memset(&SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdCallbackTable), 0, sizeof(TCallbackTable) * SLIM_STD_MEMORY_MAX_NEW_HANDLERS);

	return slim_true;
}

SLIM_API slim_bool
slim_std_memory_set_new_handler(SLIM_MemoryNewHandlerProc in_callback, slim_opaque in_arg)
{
	slim_int i;

	SLIM_ENTER(slim_std_memory_set_new_handler);
	/* Ugh!: multi task support !!, n entries */

	slim_std_memory_mutex_lock();
	for (i = 0; i < SLIM_STD_MEMORY_MAX_NEW_HANDLERS; i++) {
		if (!SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdCallbackTable)[i].fProc) {
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdCallbackTable)[i].fProc = in_callback;
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdCallbackTable)[i].fArg = in_arg;
			break;
		}
	}
	slim_std_memory_mutex_unlock();
	SLIM_ASSERT(i < SLIM_STD_MEMORY_MAX_NEW_HANDLERS);
	return i < SLIM_STD_MEMORY_MAX_NEW_HANDLERS;
}

SLIM_API slim_bool
slim_std_memory_clear_new_handler(SLIM_MemoryNewHandlerProc in_callback, slim_opaque in_arg)
{
	slim_int i;

	SLIM_ENTER(slim_std_memory_clear_new_handler);
	/* Ugh!: multi task support !!, n entries */

	slim_std_memory_mutex_lock();
	for (i = 0; i < SLIM_STD_MEMORY_MAX_NEW_HANDLERS; i++) {
		if ((SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdCallbackTable)[i].fProc == in_callback) &&
			(SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdCallbackTable)[i].fArg == in_arg)) {
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdCallbackTable)[i].fProc = slim_nil;
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdCallbackTable)[i].fArg = slim_nil;
			break;
		}
	}
	slim_std_memory_mutex_unlock();
	SLIM_ASSERT(i < SLIM_STD_MEMORY_MAX_NEW_HANDLERS);
	return i < SLIM_STD_MEMORY_MAX_NEW_HANDLERS;
}

SLIM_API void
slim_std_memory_finalize(void)
{
	SLIM_ENTER(slim_std_memory_finalize);

	SLIM_MEMORY_CHECKLOCATE;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_FINALIZE, slim_nil, slim_nil, 0, 0,0);
	/* check master pointer block */
	{
		TMasterPtrBlk *mptrblk;
		mptrblk = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryMPtrBlk);
		while (mptrblk->fNext > 0) {
			SLIM_ASSERT(mptrblk->fFree == SLIM_MEMORY_MPTRS_PER_BLK);
			mptrblk = SLIM_MEMORY_B2A(mptrblk->fNext);
		}
	}
	SLIM_ASSERT(SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryBlocks) == SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryRemainingBlocks) + SLIM_MEMORY_DEF_MPTRBLKS);
#endif
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
	slim_std_memory_protect_free(SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryProtectBase));
#endif
}

/* mutex */

#ifdef SLIM_CONFIG_MULTITHREAD
SLIM_API void
slim_std_memory_set_mutex(slim_opaque in_mutex)
{
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdMemoryMutex) = in_mutex;
}
#endif

/* memory */

SLIM_API void *
slim_std_memory_alloc(slim_int in_size)
{
	void *p;
	
	SLIM_ENTER(slim_std_memory_alloc);
	
	slim_std_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;

	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
	
 retry:
	p = slim_std_memory_alloc_block(in_size, SLIM_MEMORY_HIGH);
	if (p == slim_nil) {
#ifdef SLIM_CONFIG_MEMORY_DEBUG
		if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCMEMORY, slim_nil, p, in_size, 0, 0);
#endif
		if (slim_std_memory_invoke_new_handler(in_size))
			goto retry;
		slim_std_memory_mutex_unlock();
		return slim_nil;
	}
	slim_std_memory_lock_block(p, 1);
	slim_std_memory_check_overwrite(p, slim_true /* write*/);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_std_memory_block_set_from(p, SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom));
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCMEMORY, slim_nil, p, in_size, slim_std_memory_block_size(p),
				slim_std_memory_debug_from(p));
#endif
	slim_std_memory_mutex_unlock();
	return (slim_byte *)p + SLIM_MEMORY_CHECKOW_BYTES;
}

SLIM_API void *
slim_std_memory_zeroalloc(slim_int in_size)
{
	void *p;
	
	SLIM_ENTER(slim_std_memory_alloc);
	
	slim_std_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;

	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
	
 retry:
	p = slim_std_memory_alloc_block(in_size, SLIM_MEMORY_HIGH);
	if (p == slim_nil) {
#ifdef SLIM_CONFIG_MEMORY_DEBUG
		if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCMEMORY, slim_nil, p, in_size, 0, 0);
#endif
		if (slim_std_memory_invoke_new_handler(in_size))
			goto retry;
		slim_std_memory_mutex_unlock();
		return slim_nil;
	}
	slim_std_memory_lock_block(p, 1);
	slim_memset(p, 0, in_size);
	slim_std_memory_check_overwrite(p, slim_true /* write*/);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_std_memory_block_set_from(p, SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom));
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCMEMORY, slim_nil, p, in_size, slim_std_memory_block_size(p),
				slim_std_memory_debug_from(p));
#endif
	slim_std_memory_mutex_unlock();
	return (slim_byte *)p + SLIM_MEMORY_CHECKOW_BYTES;
}

/* The function allocates in_size bytes and returns a pointer to the allocated memory.
 * It is guaranteed that there are at least in_spare_blocks free (not necessarily contiguous) blocks after
 * the allocation.
 * If the request fails or the spare condition does not hold, the function returns slim_nil. */
void *
slim_std_memory_sparealloc(slim_int in_size, slim_int in_spare_blocks)
{
	void *p;

	slim_std_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryRemainingBlocks) < in_spare_blocks)
		goto error_exit;
	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
	p = slim_std_memory_alloc_block(in_size, SLIM_MEMORY_HIGH);
	if (p == slim_nil)
		goto error_exit;
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryRemainingBlocks) < in_spare_blocks){
		slim_std_memory_free_block(p, slim_true);
		goto error_exit;
	}
	slim_std_memory_lock_block(p, 1);
	slim_std_memory_check_overwrite(p, slim_true);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_std_memory_block_set_from(p, SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom));
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCMEMORY, slim_nil, p, in_size, slim_std_memory_block_size(p),
				slim_std_memory_debug_from(p));
#endif
	slim_std_memory_mutex_unlock();
	return (slim_byte *)p + SLIM_MEMORY_CHECKOW_BYTES;
error_exit:
	slim_std_memory_mutex_unlock();
	return slim_nil;
}

SLIM_API void
slim_std_memory_free(void *in_memory)
{
	SLIM_ENTER(slim_std_memory_free);
	
	slim_std_memory_mutex_lock();

	in_memory = (slim_byte *)in_memory - SLIM_MEMORY_CHECKOW_BYTES;
	
	slim_std_memory_check_overwrite(in_memory, slim_false /* check */);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(SLIM_MEMORY_DEBUGNOTIFY_FREEMEMORY, slim_nil, in_memory, 0, 0, 0);
#endif
	slim_std_memory_lock_block(in_memory, -1);
	slim_std_memory_free_block(in_memory, slim_true);
	slim_std_memory_mutex_unlock();
}

SLIM_API void *
slim_std_memory_realloc(void *in_memory, slim_int in_size)
{
	void *p;
	slim_bool is_compact = slim_false;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_word from;
#endif
	
	SLIM_ENTER(slim_std_memory_realloc);

	slim_std_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;

	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
	in_memory = (slim_byte *)in_memory - SLIM_MEMORY_CHECKOW_BYTES;
	slim_std_memory_check_overwrite(in_memory, slim_false /* check */);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	from = slim_std_memory_block_from(in_memory);
#endif

 retry:
	slim_std_memory_lock_block(in_memory, -1);
	p = slim_std_memory_realloc_block(in_memory, in_size, SLIM_MEMORY_HIGH);
	if (p) {
		slim_std_memory_lock_block(p, 1);
		slim_std_memory_check_overwrite(p, slim_true /* write*/);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
		slim_std_memory_block_set_from(p, from);
		if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc)) {
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_REALLOCMEMORY, in_memory, p, in_size, slim_std_memory_block_size(p), 0);
		}
#endif
		slim_std_memory_mutex_unlock();
		return (slim_byte *)p + SLIM_MEMORY_CHECKOW_BYTES;
	} else {
		slim_std_memory_lock_block(in_memory, 1);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
		if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc)) {
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_REALLOCMEMORY, in_memory, p, in_size, 0, 0);
		}
#endif
		if (!is_compact) {
			/* slim_std_memory_realloc_block() inhibits compaction */
			is_compact = slim_true;
			slim_std_memory_compact();
			goto retry;
		}
		if (slim_std_memory_invoke_new_handler(in_size))
			goto retry;
		slim_std_memory_mutex_unlock();
		return slim_nil;
	}
}

SLIM_API slim_handle
slim_std_handle_alloc(slim_int in_size)
{
	slim_handle h;

	slim_std_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;

	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
	h = slim_std_handle_alloc_x(in_size, slim_false);
	if (h)
		slim_std_memory_check_overwrite(*(void**)h, slim_true /* write*/);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc)) {
		if (h)
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCHANDLE, h, *(void**)h, in_size,
				slim_std_memory_block_size(*(void**)h), slim_std_memory_debug_from(*(void**)h));
		else
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCHANDLE, h, slim_nil, in_size, 0, 0);
	}
#endif
	slim_std_memory_mutex_unlock();
	return h;
}

SLIM_API slim_handle
slim_std_handle_zeroalloc(slim_int in_size)
{
	slim_handle h;

	slim_std_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;

	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
	h = slim_std_handle_alloc_x(in_size, slim_true);
	if (h)
		slim_std_memory_check_overwrite(*(void**)h, slim_true /* write*/);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc)) {
		if (h)
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCHANDLE, h, *(void**)h, in_size, slim_std_memory_block_size(*(void**)h),
				slim_std_memory_debug_from(*(void**)h));
		else
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCHANDLE, h, slim_nil, in_size, 0, 0);
	}
#endif
	slim_std_memory_mutex_unlock();
	return h;
}

SLIM_API slim_handle
slim_std_handle_calloc(slim_int in_elements, slim_int in_element_size)
{
	slim_handle h;
	slim_int size;

	slim_std_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;

	size = in_elements * in_element_size + SLIM_MEMORY_CHECKOW_BYTES * 2;
	h = slim_std_handle_alloc_x(size, slim_true);
	if (h)
		slim_std_memory_check_overwrite(*(void**)h, slim_true /* write*/);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc)) {
		if (h)
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCHANDLE, h, *(void**)h,
				size, slim_std_memory_block_size(*(void**)h), slim_std_memory_debug_from(*(void**)h));
		else
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCHANDLE, h, slim_nil, size, 0, 0);
	}
#endif
	slim_std_memory_mutex_unlock();
	return h;
}

/* The function allocates in_size bytes and returns a handle to the allocated memory.
 * It is guaranteed that there are at least in_spare_blocks free (not necessarily contiguous) blocks after
 * the allocation.
 * If the request fails or the spare condition does not hold, the function returns slim_nil. */
slim_handle
slim_std_handle_sparealloc(slim_int in_size, slim_int in_spare_blocks)
{
	slim_handle h;

	slim_std_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;
	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
	h = slim_std_handle_sparealloc_x(in_size, in_spare_blocks, slim_false);
	if (h)
		slim_std_memory_check_overwrite(*(void**)h, slim_true);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc)){
		if (h)
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCHANDLE, h, *(void**)h, in_size,
				slim_std_memory_block_size(*(void**)h), slim_std_memory_debug_from(*(void**)h));
		else
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(SLIM_MEMORY_DEBUGNOTIFY_ALLOCHANDLE, h, slim_nil, in_size, 0, 0);
	}
#endif
	slim_std_memory_mutex_unlock();
	return h;
}

SLIM_API void
slim_std_handle_free(slim_handle in_handle)
{
	void **h;
	
	SLIM_ENTER(slim_std_handle_free);

	slim_std_memory_mutex_lock();

	h = (void **)in_handle;
	slim_std_memory_check_overwrite(*h, slim_false /* check */);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(SLIM_MEMORY_DEBUGNOTIFY_FREEHANDLE, h, *h, 0, 0, 0);
#endif
	slim_std_memory_free_block(*h, slim_true);
	slim_std_memory_free_mptr_entry(h);
	slim_std_memory_mutex_unlock();
}

SLIM_API slim_int
slim_std_handle_size(slim_handle in_handle)
{
	void **h;
	slim_int size;

	SLIM_ENTER(slim_std_handle_size);
	slim_std_memory_mutex_lock();

	h = (void **)in_handle;
	size = slim_std_memory_block_size(*h) - SLIM_MEMORY_CHECKOW_BYTES * 2;
	slim_std_memory_mutex_unlock();
	return size;
}

SLIM_API void *
slim_std_handle_lock(slim_handle in_handle)
{
	void **h, *p;
	
	SLIM_ENTER(slim_std_handle_lock);

	slim_std_memory_mutex_lock();

	h = (void **)in_handle;
	slim_std_memory_check_overwrite(*h, slim_false /* check */);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(SLIM_MEMORY_DEBUGNOTIFY_LOCKHANDLE, h, *h, 1, 0, 0);
#endif
	slim_std_memory_lock_block(*h, 1);
	p = (slim_byte *)*h + SLIM_MEMORY_CHECKOW_BYTES;
	slim_std_memory_mutex_unlock();
	return p;
}

SLIM_API void
slim_std_handle_unlock(slim_handle in_handle)
{
	void **h;
	
	SLIM_ENTER(slim_std_handle_unlock);
	slim_std_memory_mutex_lock();

	h = (void **)in_handle;
	slim_std_memory_check_overwrite(*h, slim_false /* check */);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(SLIM_MEMORY_DEBUGNOTIFY_LOCKHANDLE, h, *h, -1, 0, 0);
#endif
	slim_std_memory_lock_block(*h, -1);
	slim_std_memory_mutex_unlock();
}

#ifdef SLIM_CONFIG_MEMORY_DEBUG
SLIM_API void *
slim_std_vhandle_locate_d(slim_vhandle in_vhandle)
{
	void **h;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
#ifdef SLIM_MEMORY_USEFRAGSPEC
	TMemFragSpec *mspec;
#endif
	slim_int block;
	TMemBlock *mp;
#endif

	h = (void **)in_vhandle;
	slim_std_memory_check_overwrite(*h, slim_false /* check */);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	block = SLIM_MEMORY_A2B(*h);
	mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block];
	SLIM_ASSERT(mp->uAllocBlock.fType >= 0); /* Don't locate free block */
#ifdef SLIM_MEMORY_USEFRAGSPEC
	if (mp->uAllocBlock.fType > 0) { /* Fragment */
		mspec = (TMemFragSpec *)(((slim_byte *)*h) - SLIM_MEMORY_FRAGSPEC_SIZE);
		SLIM_ASSERT(mspec->fFrom != SLIM_MEMORY_FROM_FREED);
	}
#endif
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_LOCATEVHANDLE, in_vhandle, *h, 1, 0, 0);
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryLocateCount)++;
#endif
	return (slim_byte *)*h + SLIM_MEMORY_CHECKOW_BYTES;
}

SLIM_API void
slim_std_vhandle_unlocate_d(slim_vhandle in_vhandle)
{
	void **h;

	h = (void **)in_vhandle;
	slim_std_memory_check_overwrite(*h, slim_false /* check */);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_LOCATEVHANDLE, in_vhandle, *h, -1, 0, 0);
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryLocateCount)--;
	SLIM_ASSERT(SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryLocateCount)>=0);
#endif
}

SLIM_API void *
slim_std_handle_locate_d(slim_handle in_handle)
{
	void **h;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
#ifdef SLIM_MEMORY_USEFRAGSPEC
	TMemFragSpec *mspec;
#endif
	slim_int block;
	TMemBlock *mp;
#endif

	h = (void **)in_handle;
	slim_std_memory_check_overwrite(*h, slim_false /* check */);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	block = SLIM_MEMORY_A2B(*h);
	mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block];
	SLIM_ASSERT(mp->uAllocBlock.fType >= 0); /* Don't locate free block */
#ifdef SLIM_MEMORY_USEFRAGSPEC
	if (mp->uAllocBlock.fType > 0) { /* Fragment */
		mspec = (TMemFragSpec *)(((slim_byte *)*h) - SLIM_MEMORY_FRAGSPEC_SIZE);
		SLIM_ASSERT(mspec->fFrom != SLIM_MEMORY_FROM_FREED);
	}
#endif
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_LOCATEHANDLE, in_handle, *h, 1, 0, 0);
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryLocateCount)++;
#endif
	return (slim_byte *)*h + SLIM_MEMORY_CHECKOW_BYTES;
}

SLIM_API void
slim_std_handle_unlocate_d(slim_handle in_handle)
{
	void **h;

	h = (void **)in_handle;
	slim_std_memory_check_overwrite(*h, slim_false /* check */);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_LOCATEHANDLE, in_handle, *h, -1, 0, 0);
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryLocateCount)--;
	SLIM_ASSERT(SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryLocateCount)>=0);
#endif
}
#endif /* SLIM_CONFIG_MEMORY_DEBUG */

SLIM_API slim_vhandle
slim_std_vhandle_alloc(slim_int in_size)
{
	slim_vhandle h;
	
	slim_std_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;

	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
	h = (slim_vhandle)slim_std_handle_alloc_x(in_size, slim_false);
	if (h)
		slim_std_memory_check_overwrite(*(void**)h, slim_true /* write*/);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc)) {
		if (h)
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCVHANDLE, h, *(void**)h, in_size, slim_std_memory_block_size(*(void**)h),
				slim_std_memory_debug_from(*(void**)h));
		else
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCVHANDLE, h, slim_nil, in_size, 0, 0);
	}
#endif
	slim_std_memory_mutex_unlock();
	return h;
}

SLIM_API slim_vhandle
slim_std_vhandle_zeroalloc(slim_int in_size)
{
	slim_vhandle h;

	slim_std_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;

	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
	h = (slim_vhandle)slim_std_handle_alloc_x(in_size, slim_true);
	if (h)
		slim_std_memory_check_overwrite(*(void**)h, slim_true /* write*/);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc)) {
		if (h)
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCVHANDLE, h, *(void**)h, in_size, slim_std_memory_block_size(*(void**)h),
				slim_std_memory_debug_from(*(void**)h));
		else
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCVHANDLE, h, slim_nil, in_size, 0, 0);
	}
#endif
	slim_std_memory_mutex_unlock();
	return h;
}

SLIM_API slim_vhandle
slim_std_vhandle_calloc(slim_int in_elements, slim_int in_element_size)
{
	slim_vhandle h;
	slim_int size;

	slim_std_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;

	size = in_elements * in_element_size + SLIM_MEMORY_CHECKOW_BYTES * 2;
	h = (slim_vhandle)slim_std_handle_alloc_x(size, slim_true);
	if (h)
		slim_std_memory_check_overwrite(*(void**)h, slim_true /* write*/);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc)) {
		if (h)
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCVHANDLE, h, *(void**)h,
				size, slim_std_memory_block_size(*(void**)h), slim_std_memory_debug_from(*(void**)h));
		else
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCVHANDLE, h, slim_nil, size, 0, 0);
	}
#endif
	slim_std_memory_mutex_unlock();
	return h;
}

/* The function allocates in_size bytes and returns a handle to the variable-size allocated memory.
 * It is guaranteed that there are at least in_spare_blocks free (not necessarily contiguous) blocks after
 * the allocation.
 * If the request fails or the spare condition does not hold, the function returns slim_nil. */
slim_vhandle
slim_std_vhandle_sparealloc(slim_int in_size, slim_int in_spare_blocks)
{
	slim_vhandle h;
	
	slim_std_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;
	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
	h = (slim_vhandle)slim_std_handle_sparealloc_x(in_size, in_spare_blocks, slim_false);
	if (h)
		slim_std_memory_check_overwrite(*(void**)h, slim_true);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc)){
		if (h)
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCVHANDLE, h, *(void**)h, in_size, slim_std_memory_block_size(*(void**)h),
				slim_std_memory_debug_from(*(void**)h));
		else
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(SLIM_MEMORY_DEBUGNOTIFY_ALLOCVHANDLE, h, slim_nil, in_size, 0, 0);
	}
#endif
	slim_std_memory_mutex_unlock();
	return h;
}

SLIM_API void
slim_std_vhandle_free(slim_vhandle in_vhandle)
{
	void **h;
	
	SLIM_ENTER(slim_std_vhandle_free);

	slim_std_memory_mutex_lock();

	h = (void **)in_vhandle;
	slim_std_memory_check_overwrite(*h, slim_false /* check */);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(SLIM_MEMORY_DEBUGNOTIFY_FREEVHANDLE, h, *h, 0, 0, 0);
#endif
	slim_std_memory_free_block(*h, slim_true);
	slim_std_memory_free_mptr_entry(h);
	slim_std_memory_mutex_unlock();
}

SLIM_API slim_int
slim_std_vhandle_size(slim_vhandle in_vhandle)
{
	void **h;
	slim_int size;

	SLIM_ENTER(slim_std_vhandle_size);
	slim_std_memory_mutex_lock();

	h = (void **)in_vhandle;
	size = slim_std_memory_block_size(*h) - SLIM_MEMORY_CHECKOW_BYTES * 2;
	slim_std_memory_mutex_unlock();
	return size;
}

SLIM_API void *
slim_std_vhandle_lock(slim_vhandle in_vhandle)
{
	void **h, *p;
	
	SLIM_ENTER(slim_std_vhandle_lock);
	slim_std_memory_mutex_lock();

	h = (void **)in_vhandle;
	slim_std_memory_check_overwrite(*h, slim_false /* check */);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(SLIM_MEMORY_DEBUGNOTIFY_LOCKVHANDLE, h, *h, 1, 0, 0);
#endif
	slim_std_memory_lock_block(*h, 1);
	p = (slim_byte *)*h + SLIM_MEMORY_CHECKOW_BYTES;
	slim_std_memory_mutex_unlock();
	return p;
}

SLIM_API void
slim_std_vhandle_unlock(slim_vhandle in_vhandle)
{
	void **h;
	
	SLIM_ENTER(slim_std_vhandle_unlock);
	slim_std_memory_mutex_lock();

	h = (void **)in_vhandle;
	slim_std_memory_check_overwrite(*h, slim_false /* check */);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(SLIM_MEMORY_DEBUGNOTIFY_LOCKVHANDLE, h, *h, -1, 0, 0);
#endif
	slim_std_memory_lock_block(*h, -1);
	slim_std_memory_mutex_unlock();
}

SLIM_API slim_bool
slim_std_vhandle_realloc(slim_vhandle in_vhandle, slim_int in_size)
{
	void **h, *p;
	slim_bool is_compact = slim_false;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_word from;
#endif
	
	SLIM_ENTER(slim_std_vhandle_realloc);

	slim_std_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;

	h = (void **)in_vhandle;
	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
	slim_std_memory_check_overwrite(*h, slim_false /* check */);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	from = slim_std_memory_block_from(*h);
#endif

 retry:
	p = slim_std_memory_realloc_block(*h, in_size, SLIM_FLAG_NONE);
	if (p == slim_nil){
		slim_std_memory_block_set_mptr(*h, h);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
		slim_std_memory_block_set_from(*h, from);
		if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_REALLOCVHANDLE, slim_nil, slim_nil, in_size, 0, 0);
#endif
		if (!is_compact) {
			/* slim_std_memory_realloc_block() inhibits compaction */
			is_compact = slim_true;
			slim_std_memory_compact();
			goto retry;
		}
		if (slim_std_memory_invoke_new_handler(in_size))
			goto retry;
		slim_std_memory_mutex_unlock();
		return slim_false;
	}
	slim_std_memory_check_overwrite(p, slim_true /* write*/);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	/* call back, before set new info */
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_REALLOCVHANDLE, h, p, in_size, slim_std_memory_block_size(p), 0);
#endif
	slim_std_memory_block_set_mptr(p, h);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_std_memory_block_set_from(p, from);
#endif
	*h = p;
	slim_std_memory_mutex_unlock();
	return slim_true;
}

SLIM_API void
slim_std_memory_disable_compact(slim_bool in_disable)
{
	slim_std_memory_mutex_lock();
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_DisableCompaction) = in_disable;
	slim_std_memory_mutex_unlock();
}

static void
slim_std_memory_movelo_block(slim_int in_block)
{
	TMemBlock *mp;
	slim_int sz;
	void *p, *q, **mptr;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_int from;
#endif	
	
	mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[in_block];
	SLIM_ASSERT(mp->uAllocBlock.fType == 0);
	if (mp->uAllocBlock.fLockCount != 0){
		SLIM_ASSERT(mp->uAllocBlock.fLockCount > 0);
		return;
	}
	/* Free and allocate. This moves in_block to lower address. */
	p = SLIM_MEMORY_B2A(in_block);
	sz = mp->uAllocBlock.fSize << SLIM_MEMORY_BLOG;
	mptr = mp->uAllocBlock.fMasterPtr; SLIM_ASSERT(mptr);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	from = slim_std_memory_block_from(p);
#endif
	slim_std_memory_free_block(p, slim_false);
	q = slim_std_memory_alloc_block(sz, SLIM_FLAG_NONE | SLIM_MEMORY_DONOT_COMPACTION); SLIM_ASSERT(q);
		/* Depends on behavior of slim_std_memory_alloc_block(). It searches free block from low address */
	if (q != p){
		SLIM_ASSERT(q < p);
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
		slim_std_memory_lock_block(q, 1);
		slim_std_memory_protect_block(p, sz, slim_true);
#endif
		slim_memmove(q, p, sz);
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
		slim_std_memory_lock_block(q, -1);
#endif
		/* update master pointer */
		*mptr = q;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
		slim_std_memory_block_set_from(q, from);
		if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(SLIM_MEMORY_DEBUGNOTIFY_MOVEBLOCK, p, q, (slim_int)mptr, 0, 0);
#endif
	}
	/* update master pointer (slim_std_memory_free_block update mptr) */
	slim_std_memory_block_set_mptr(q, mptr);
}

void
slim_std_memory_heap_static_info(TMemoryHeapStaticInfo *out_info)
{
	out_info->fBlockSize = SLIM_MEMORY_BSIZE;
}

void
slim_std_memory_heap_dynamic_info(TMemoryHeapDynamicInfo *out_info)
{
	out_info->fRemainingBlocks = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryRemainingBlocks);
}

void
slim_std_memory_get_free_size(slim_int *out_total, slim_int *out_longest)
{
	slim_int block, i;

	block = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[-1].uFree.fNext;
	*out_total = *out_longest = 0;

	/* ckeck blocks */
	while (block != -1) {
		slim_int free_blocks = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block].uFree.fSize;
		if (free_blocks > *out_longest)
			*out_longest = free_blocks;
		*out_total += free_blocks;
		block = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block].uFree.fNext;
	}
	*out_total *= SLIM_MEMORY_BSIZE;

	/* check flagments */
	for (i = 0; i < SLIM_MEMORY_BLOG; i++) {
		slim_int frag_block;
		frag_block = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFragBlk)[i];
		if (frag_block >= 0) {
			/* a free fragment is found */
			*out_total += SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[frag_block].uAllocFrag.fFree * ((1 << i) - SLIM_MEMORY_FRAGSPEC_SIZE);
		}
	}
}

/* --------------------------------------------------------------------- */
/* Helper Function for Efficient Backward First-fit Compaction           */
/* --------------------------------------------------------------------- */
static slim_bool
slim_std_memory_compact_block(slim_int in_next_free, slim_int in_prev_free, slim_int in_first_free_size, slim_int *out_min_alloc_size)
{
	slim_int alloc, alloc_size, prev_free_back;
	TMemBlock *alloc_mp;

	prev_free_back = in_prev_free + SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[in_prev_free].uFree.fSize;
	alloc = in_next_free;
	while (alloc > prev_free_back) {
		alloc_mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[alloc - 1];
		if (alloc_mp->uAllocBlock.fType > 0) {
			/* fragment block, skip */
			alloc--;
		} else {
			/* allocated block */
			alloc_size = alloc_mp->uAllocBlock.fSize;
			alloc -= alloc_size;
			alloc_mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[alloc];
			SLIM_ASSERT(alloc_mp->uAllocBlock.fSize == alloc_size);
			SLIM_ASSERT(alloc_mp->uAllocBlock.fType == 0);
			if (alloc_mp->uAllocBlock.fLockCount == 0) {
				if (alloc_size <= in_first_free_size) {
					/* Found */
					slim_std_memory_movelo_block(alloc);
					SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[alloc].uFree.fCompactHint = 0;
					return slim_true;
				}
				if (*out_min_alloc_size > alloc_size) {
					*out_min_alloc_size = alloc_size;
				}
			}
		}
	}
	/* Not Found */
	return slim_false;
}

/* --------------------------------------------------------------------- */
/* Efficient Backward First-fit Compaction                               */
/* --------------------------------------------------------------------- */
SLIM_API void
slim_std_memory_compact(void)
{
	slim_int prev_free, next_free, first_free, first_free_size, alloc, lower_bound, upper_bound, heap_blocks;
	slim_int min_alloc_size;
	TMemBlock *alloc_mp;

	SLIM_ENTER(slim_std_memory_compact);

	SLIM_MEMORY_CHECKLOCATE;
	SLIM_DP(("Memory Compaction"));

	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_DisableCompaction))
		return;

	/* If two or more free-blocks don't exist, we do nothing */
	first_free = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[-1].uFree.fNext;
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[first_free].uFree.fNext == -1)
		return;

	heap_blocks = ((slim_byte *)SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapBreak) - (slim_byte *)SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapBase)) >> SLIM_MEMORY_BLOG;
	lower_bound = -1;
	upper_bound = heap_blocks;
	
	/* compact_hint memorizes minimum alloc-block size between prev_free and next_free */
	/* All compact_hint are initialized to 0 */
	prev_free = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[-1].uFree.fPrev;
	while (prev_free != -1) {
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[prev_free].uFree.fCompactHint = 0;
		prev_free = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[prev_free].uFree.fPrev;
	}

	while (lower_bound < upper_bound &&
	       SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[-1].uFree.fPrev].uFree.fPrev > lower_bound) {
	compact_again:
		/* Initialization for each step */
		first_free = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[-1].uFree.fNext;
		while (first_free <= lower_bound) {
			first_free = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[first_free].uFree.fNext;
		}
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[first_free].uFree.fCompactHint = 0;
		first_free_size = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[first_free].uFree.fSize;
		prev_free = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[-1].uFree.fPrev;
		while (prev_free >= upper_bound) {
			prev_free = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[prev_free].uFree.fPrev;
		}
		next_free = upper_bound;
		/* Search for alloc block such that it's size is smaller than first_free_size. */
		while(prev_free > lower_bound) {
			if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[prev_free].uFree.fCompactHint <= first_free_size) {
				/* The maximum which min_alloc_size may become. */
				min_alloc_size = heap_blocks;
				if (slim_std_memory_compact_block(next_free, prev_free, first_free_size, &min_alloc_size))
					goto compact_again;
				if (next_free == upper_bound && min_alloc_size == heap_blocks)
					upper_bound = prev_free;
				SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[prev_free].uFree.fCompactHint = (slim_short)min_alloc_size;
			}
			next_free = prev_free;
			prev_free = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[prev_free].uFree.fPrev;
		}
		/* Not Found */
		/* Shift alloc-blocks immediately above first_free */
		next_free = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[first_free].uFree.fNext;
		alloc = first_free + SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[first_free].uFree.fSize;
		while (alloc < next_free) {
			alloc_mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[alloc];
			if (alloc_mp->uAllocBlock.fType != 0 || alloc_mp->uAllocBlock.fLockCount > 0) {
				lower_bound = first_free;
				break;
			}
			slim_std_memory_movelo_block(alloc);
			alloc += SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[alloc].uAllocBlock.fSize;
		}
	}
}

#ifdef SLIM_CONFIG_MEMORY_DEBUG

slim_char *
slim_memory_debug_from_name(slim_word in_from, slim_int *out_len)
{
	switch (in_from) {
	case SLIM_FROM_ANON:
		*out_len = 11; return SLIM_T("[anonymous]");

	case SLIM_MEMORY_FROM_HEADER:
		*out_len = 20;	return SLIM_T("[Memory Heap Header]");
	case SLIM_MEMORY_FROM_MPTR:
		*out_len = 22; return SLIM_T("[Master Pointer Block]");
	case SLIM_MEMORY_FROM_TMEMNODE:
		*out_len = 10; return SLIM_T("[TMemNode]");
	case SLIM_MEMORY_FROM_TPTRMEMNODE:
		*out_len = 13; return SLIM_T("[TPtrMemNode]");

	case SLIM_COLL_FROM_BAG:
		*out_len = 6; return SLIM_T("[TBag]");
	case SLIM_COLL_FROM_SPECLIST:
		*out_len = 11; return SLIM_T("[TSpecList]");
	case SLIM_COLL_FROM_OPAQUELIST:
		*out_len = 13; return SLIM_T("[TOpaqueList]");
	case SLIM_COLL_FROM_SPECARRAY:
		*out_len = 12; return SLIM_T("[TSpecArray]");
	case SLIM_COLL_FROM_OPAQUEARRAY:
		*out_len = 14; return SLIM_T("[TOpaqueArray]");
	case SLIM_COLL_FROM_LINEARARRAY:
		*out_len = 14; return SLIM_T("[TLinearArray]");
	case SLIM_COLL_FROM_FASTVARBAG:
		*out_len = 13; return SLIM_T("[TFastVarBag]");
	case SLIM_COLL_FROM_VARBAG:
		*out_len = 9; return SLIM_T("[TVarBag]");
	case SLIM_COLL_FROM_TREE:
		*out_len = 7; return SLIM_T("[TTree]");
	case SLIM_COLL_FROM_MULTITABLE_HASH:
		*out_len = 17; return SLIM_T("[TMultiTableHash]");

	case SLIM_STRING_FROM_TSTRING:
		*out_len = 9; return SLIM_T("[TString]");
	case SLIM_STRING_FROM_TFIXEDSTRING:
		*out_len = 14; return SLIM_T("[TFixedString]");
	case SLIM_STRING_FROM_TURLSTRING:
		*out_len = 12; return SLIM_T("[TURLString]");
	case SLIM_STRING_FROM_TCONTENTSTRING:
		*out_len = 16; return SLIM_T("[TContentString]");

	case SLIM_CONTENT_FROM_TCONTENT:
		*out_len = 10; return SLIM_T("[TContent]");
	case SLIM_CONTENT_FROM_TCONTENTSPEC:
		*out_len = 14; return SLIM_T("[TContentSpec]");
	case SLIM_CONTENT_FROM_CORESPEC:
		*out_len = 18; return SLIM_T("[TContentCoreSpec]");
	case SLIM_CONTENT_FROM_THTTPCHANNEL:
		*out_len = 14; return SLIM_T("[THTTPChannel]");
	case SLIM_CONTENT_FROM_TFILEPCHANNEL:
		*out_len = 15; return SLIM_T("[TFilepChannel]");
#ifdef SLIM_CONFIG_USE_DVB_SCHEME
	case SLIM_CONTENT_FROM_TDVBCHANNEL:
		*out_len = 13; return SLIM_T("[TDVBChannel]");
#endif
	case SLIM_CONTENT_FROM_TDATAPCHANNEL:
		*out_len = 15; return SLIM_T("[TDatapChannel]");
	case SLIM_CONTENT_FROM_CONTENTBUF:
		*out_len = 23; return SLIM_T("[TContentSpec.fContent]");

	case SLIM_GUIBASE_FROM_REGION:
		*out_len = 9; return SLIM_T("[TRegion]");
	case SLIM_GUIBASE_FROM_PIXELMAP:
		*out_len = 11; return SLIM_T("[TPixelMap]");

	case SLIM_HTTP_FROM_STREAM:
		*out_len = 13; return SLIM_T("[THTTPStream]");
	case SLIM_HTTP_FROM_DNS_CACHE:
		*out_len = 23; return SLIM_T("[THTTPStream DNS Cache]");
	case SLIM_HTTP_FROM_AUTH_CACHE:
		*out_len = 24; return SLIM_T("[THTTPStream Auth Cache]");
	case SLIM_HTTP_FROM_HTTP_CACHE:
		*out_len = 12; return SLIM_T("[HTTP Cache]");
	case SLIM_HTTP_FROM_RECEIVED_HEADER:
		*out_len = 22; return SLIM_T("[HTTP Received Header]");
	case SLIM_HTTP_FROM_COOKIES:
		*out_len = 14; return SLIM_T("[HTTP Cookies]");
	case SLIM_HTTP_FROM_CREDENTIALTMP:
		*out_len = 21; return SLIM_T("[THTTPCredentialTemp]");

	case SLIM_SSL_FROM_SSL:
		*out_len = 5; return SLIM_T("[SSL]");
	case SLIM_SSL_FROM_ASN1:
		*out_len = 7; return SLIM_T("[ASN.1]");
	case SLIM_SSL_FROM_PKCS:
		*out_len = 6; return SLIM_T("[PKCS]");

	case SLIM_CODEC_FROM_GIF:
		*out_len = 5; return SLIM_T("[GIF]");
	case SLIM_CODEC_FROM_PNG:
		*out_len = 5; return SLIM_T("[PNG]");
	case SLIM_CODEC_FROM_MNG:
		*out_len = 5; return SLIM_T("[MNG]");
	case SLIM_CODEC_FROM_JPG:
		*out_len = 6; return SLIM_T("[JPEG]");
	case SLIM_CODEC_FROM_BMP:
		*out_len = 5; return SLIM_T("[BMP]");
	case SLIM_CODEC_FROM_ICO:
		*out_len = 5; return SLIM_T("[ICO]");

	case SLIM_BROWSER_FROM_BROWSER:
		*out_len = 10; return SLIM_T("[TBrowser]");
	case SLIM_BROWSER_FROM_CSSDICT:
		*out_len = 10; return SLIM_T("[TCSSDict]");
	case SLIM_BROWSER_FROM_DOM:
		*out_len = 10; return SLIM_T("[TDOMBind]");
	case SLIM_BROWSER_FROM_HISTORY:
		*out_len = 17; return SLIM_T("[TBrowserHistory]");
	case SLIM_BROWSER_FROM_PAGE_DEPOT:
		*out_len = 12; return SLIM_T("[TPageDepot]");
	
	case SLIM_NETDOC_FROM_DOC_TREE:
		*out_len = 10; return SLIM_T("[TDocTree]");

	case SLIM_LAYOUT_FROM_PAGE_LAYOUT:
		*out_len = 13; return SLIM_T("[TPageLayout]");
	case SLIM_LAYOUT_FROM_ELEMENT_STYLE:
		*out_len = 15; return SLIM_T("[TElementStyle]");
	case SLIM_LAYOUT_FROM_BOX_TREE:
		*out_len = 14; return SLIM_T("[THTMLBoxTree]");
	case SLIM_LAYOUT_FROM_EDITOR:
		*out_len = 13; return SLIM_T("[TPageEditor]");

	case SLIM_WAVE_FROM_WND:
		*out_len = 10; return SLIM_T("[WAVE Wnd]");
	case SLIM_WAVE_FROM_GRAPHICS:
		*out_len = 15; return SLIM_T("[WAVE Graphics]");
	case SLIM_WAVE_FROM_EVENT:
		*out_len = 12; return SLIM_T("[WAVE Event]");
	case SLIM_WAVE_FROM_TIMER:
		*out_len = 12; return SLIM_T("[WAVE Timer]");
	case SLIM_WAVE_FROM_CURSOR:
		*out_len = 13; return SLIM_T("[WAVE Cursor]");
	case SLIM_WAVE_FROM_COMPO_LIST:
		*out_len = 16; return SLIM_T("[WAVE ListCompo]");

	case SLIM_JS_FROM_JS:
		*out_len = 4; return SLIM_T("[JS]");
	case SLIM_JS_FROM_TJSSTRING:
		*out_len = 11; return SLIM_T("[TJSString]");
	case SLIM_JS_FROM_TJSLISTCONTAINER:
		*out_len = 18; return SLIM_T("[TJSListContainer]");

	case SLIM_REGEXP_FROM_REGEXP:
		*out_len = 8; return SLIM_T("[RegExp]");

	case SLIM_NSPLUGIN_FROM_BROWSER:
		*out_len = 18; return SLIM_T("[NSPlugin Browser]");
	case SLIM_NSPLUGIN_FROM_PLUGIN:
		*out_len = 17; return SLIM_T("[NSPlugin Plugin]");

#ifdef SLIM_CONFIG_LOOM
	case SLIM_LOOM_FROM_JSCLASS:
		*out_len = 14; return SLIM_T("[Loom JSClass]");
	case SLIM_LOOM_FROM_JSCONTEXT:
		*out_len = 16; return SLIM_T("[Loom JSContext]");
	case SLIM_LOOM_FROM_JSTHREAD:
		*out_len = 15; return SLIM_T("[Loom JSThread]");
	case SLIM_LOOM_FROM_JSTHREAD_PARSE:
		*out_len = 21; return SLIM_T("[Loom JSThread PARSE]");
	case SLIM_LOOM_FROM_JSTHREAD_PROGRESS:
		*out_len = 24; return SLIM_T("[Loom JSThread PROGRESS]");
	case SLIM_LOOM_FROM_OBJECT:
		*out_len = 15; return SLIM_T("[Loom JSObject]");
	case SLIM_LOOM_FROM_OBJECT_GET:
		*out_len = 19; return SLIM_T("[Loom JSObject Get]");
	case SLIM_LOOM_FROM_OBJECT_GETSSW:
		*out_len = 22; return SLIM_T("[Loom JSObject GetSSW]");
	case SLIM_LOOM_FROM_OBJECT_INVOKEGETSS:
		*out_len = 27; return SLIM_T("[Loom JSObject InvokeGetSS]");
	case SLIM_LOOM_FROM_OBJECT_PUTSSW:
		*out_len = 22; return SLIM_T("[Loom JSObject PutSSW]");
	case SLIM_LOOM_FROM_OBJECT_PUTSS:
		*out_len = 21; return SLIM_T("[Loom JSObject PutSS]");
	case SLIM_LOOM_FROM_OBJECT_PUTSSSS:
		*out_len = 23; return SLIM_T("[Loom JSObject PutSSSS]");
	case SLIM_LOOM_FROM_CCODEOBJECT:
		*out_len = 18; return SLIM_T("[Loom CCodeObject]");
	case SLIM_LOOM_FROM_DELAYCCODEOBJECT:
		*out_len = 23; return SLIM_T("[Loom DelayCCodeObject]");
	case SLIM_LOOM_FROM_OBJOBJ:
		*out_len = 13; return SLIM_T("[Loom ObjObj]");
	case SLIM_LOOM_FROM_OBJOBJ_DOM_GETOWNREFK:
		*out_len = 22; return SLIM_T("[Loom ObjObj DOM RefK]");
	case SLIM_LOOM_FROM_OBJOBJ_DOM_GETOWNREF:
		*out_len = 21; return SLIM_T("[Loom ObjObj DOM Ref]");
	case SLIM_LOOM_FROM_OBJOBJ_GETOWNREFK:
		*out_len = 18; return SLIM_T("[Loom ObjObj RefK]");
	case SLIM_LOOM_FROM_OBJOBJ_GETOWNREF:
		*out_len = 17; return SLIM_T("[Loom ObjObj Ref]");
	case SLIM_LOOM_FROM_OBJOBJ_DEFINEGETTERSETTER:
		*out_len = 26; return SLIM_T("[Loom ObjObj GetterSetter]");
	case SLIM_LOOM_FROM_ERROROBJECT:
		*out_len = 18; return SLIM_T("[Loom ErrorObject]");
	case SLIM_LOOM_FROM_DATEOBJECT:
		*out_len = 17; return SLIM_T("[Loom DateObject]");
	case SLIM_LOOM_FROM_FUNCTIONOBJECT:
		*out_len = 21; return SLIM_T("[Loom FunctionObject]");
	case SLIM_LOOM_FROM_STRING:
		*out_len = 15; return SLIM_T("[Loom JSString]");
	case SLIM_LOOM_FROM_STRING_FORMAT:
		*out_len = 22; return SLIM_T("[Loom JSString Format]");
	case SLIM_LOOM_FROM_CELLFUNCTION:
		*out_len = 19; return SLIM_T("[Loom CellFunction]");
	case SLIM_LOOM_FROM_CELLFRAMEUSERDATA:
		*out_len = 24; return SLIM_T("[Loom CellFrameUserData]");
	case SLIM_LOOM_FROM_PROGRESSIVEMETHOD:
		*out_len = 24; return SLIM_T("[Loom ProgressiveMethod]");
	case SLIM_LOOM_FROM_PROGRESSIVEPROPERTY:
		*out_len = 22; return SLIM_T("[Loom ProgressiveProp]");
	case SLIM_LOOM_FROM_STRING_UTF16:
		*out_len = 20; return SLIM_T("[Loom String(UTF16)]");
	case SLIM_LOOM_FROM_STRING_ARCHCHARSET:
		*out_len = 19; return SLIM_T("[Loom String(Arch)]");
#endif /* end  SLIM_CONFIG_LOOM */

	case SLIM_FROM_DEBUG:
		*out_len = 7; return SLIM_T("[Debug]");

	default:
		*out_len = 2; return SLIM_T("[]");
	}
}

slim_char *
slim_std_memory_debug_from_name(slim_word in_from)
{
	slim_char *p, *q;
	slim_int i, len;
	slim_word from;

	p = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFromName)[0];
	for (i = 0; i < 4; i++){
		if (in_from == 0)
			break;
		from = (in_from & 0xFF);
		q = slim_memory_debug_from_name(from, &len);
		if (len > 0) {
			slim_memcpy(p, q, len);
			p += len;
		}
		in_from >>= 8;
	}
	*p = 0;
	return &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFromName)[0];
}

#endif /* SLIM_CONFIG_MEMORY_DEBUG */

#ifdef SLIM_CONFIG_DEBUG

static void
slim_std_memory_debug_dump_alloc(slim_int in_block, slim_bool in_showfrag, slim_bool in_showstring)
{
	slim_byte *addr, fragmap[SLIM_MEMORY_BSIZE];
	slim_int type, sz, lock, i;
	slim_word from;
	slim_char *name;
	
	addr = SLIM_MEMORY_B2A(in_block);
	type = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[in_block].uAllocBlock.fType;
	from = SLIM_FROM_ANON;
	if (type == 0){
		sz = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[in_block].uAllocBlock.fSize << SLIM_MEMORY_BLOG;
		lock = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[in_block].uAllocBlock.fLockCount;
		name = SLIM_T("[unknown]");
#ifdef SLIM_CONFIG_MEMORY_DEBUG
		from = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[in_block].uAllocBlock.fFrom;
		name = slim_std_memory_debug_from_name(from);
#endif
	}else{
		sz = SLIM_MEMORY_BSIZE;
	}
	if (type == 0){
		SLIM_DP(("#0x%08X--(%dK)--0x%08X: LOCK=%d %s", addr, sz / 1024, addr + sz - 1, lock, name));
	}else{
		SLIM_DP(("*0x%08X--(%dK)--0x%08X: FRAG=%d USED=%d/%d", addr, sz / 1024, addr + sz - 1, 1 << type,
			sz / (1 << type) - SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[in_block].uAllocFrag.fFree, sz / (1 << type)));
		if (in_showfrag){
			slim_int free_frag_off;
			slim_memset(fragmap, 1, sizeof(fragmap));
			/* All fragments after fToBeSplit are free */
			free_frag_off = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[in_block].uAllocFrag.fToBeSplit;
			if (free_frag_off)
				slim_memset(&fragmap[free_frag_off / (1 << type)], 0, (SLIM_MEMORY_BSIZE - free_frag_off) / (1 << type));
			/* Free fragment list entries are free */
			free_frag_off = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[in_block].uAllocFrag.fFreeList;
			while (free_frag_off >= 0) {
				fragmap[free_frag_off / (1 << type)] = 0;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
				SLIM_ASSERT(((TMemFragList*)(addr + free_frag_off))->fFragType == SLIM_MEMORY_FRAGTYPE_FREE);
#endif
				free_frag_off = ((TMemFragList*)(addr + free_frag_off))->fNext;
			}
			for (i = 0; i < SLIM_MEMORY_BSIZE / (1 << type); i++){
				if (fragmap[i]){
					name = SLIM_T("[unknown]");
#ifdef SLIM_CONFIG_MEMORY_DEBUG
					from = ((TMemFragSpec *)(addr + (1 << type) * i))->fFrom;
					name = slim_std_memory_debug_from_name(from);
#endif
					SLIM_DPW(("   -0x%08X--0x%08X: ", addr + (1 << type) * i, addr + (1 << type) * (i + 1) - 1));
					if (in_showstring){
						slim_char *str_addr;
						str_addr = addr + (1 << type) * i + SLIM_MEMORY_FRAGSPEC_SIZE;
						if ((from & 0xFF) == SLIM_STRING_FROM_TSTRING){
							SLIM_DP(("%s \"%s\"", name, str_addr));
						}else if ((from & 0xFF) == SLIM_STRING_FROM_TFIXEDSTRING){
#ifndef SLIM_CONFIG_FIXEDSTRING_REPLACE_STRING
#ifdef SLIM_STRING_H							
							iTFixedString *fs = (iTFixedString *)str_addr;
							SLIM_DP(("%s (refcount %d) \"%s\"", name,
								fs->fRefCount, &fs->fString[0]));
#endif
#else
							SLIM_DP(("%s \"%s\"", name, str_addr));
#endif
						}else{
							SLIM_DP(("%s", name));
						}
					}else{
						SLIM_DP(("%s", name));
					}
				}
			}
		}
	}
}

static void
slim_std_memory_debug_dump_free(slim_int in_block)
{
	slim_byte *addr;
	slim_int sz;

	addr = SLIM_MEMORY_B2A(in_block);
	sz = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[in_block].uFree.fSize << SLIM_MEMORY_BLOG;
	SLIM_DP((" 0x%08X--(%dK)--0x%08X: FREE", addr, sz / 1024, addr + sz - 1));
}

static void
slim_std_memory_debug_dump_x(slim_bool in_showfrag, slim_bool in_showstring)
{
	slim_int heap_blocks, prev, next, block;

	SLIM_DP(("*** Memory Map ***"));
	heap_blocks = ((slim_byte *)SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapBreak) - (slim_byte *)SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapBase)) >> SLIM_MEMORY_BLOG;
	prev = -1;
	for (;;){
		next = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[prev].uFree.fNext;
		if (prev != -1)
			block = prev + SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[prev].uFree.fSize;
		else
			block = 0;
		for (;;){
			slim_std_memory_debug_dump_alloc(block, in_showfrag, in_showstring);
			if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block].uAllocBlock.fType == 0)
				block += SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block].uAllocBlock.fSize;
			else
				block ++;
			if (block == next || block == heap_blocks)
				break;
		}
		if (next == -1)
			break;
		slim_std_memory_debug_dump_free(next);
		prev = next;
	}
	SLIM_DP(("******************"));
}

void
slim_std_memory_debug_dump(slim_bool in_showfrag)
{
	slim_std_memory_debug_dump_x(in_showfrag, slim_false);
}

void
slim_std_memory_debug_dump_string(slim_bool in_showfrag)
{
	slim_std_memory_debug_dump_x(in_showfrag, slim_true);
}

#endif /* SLIM_CONFIG_DEBUG */

#ifdef SLIM_CONFIG_MEMORY_DEBUG

slim_word
slim_std_memory_debug_from(void *in_addr)
{
	slim_int block, type;
	slim_word from;

	block = SLIM_MEMORY_A2B(in_addr);
	type = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block].uAllocBlock.fType;
	if (type == 0)
		from = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block].uAllocBlock.fFrom;
	else
		from = ((TMemFragSpec *)((slim_byte *)in_addr - SLIM_MEMORY_FRAGSPEC_SIZE))->fFrom;
	return from;
}


slim_bool
slim_std_memory_debug_from_equal(slim_word in_from, slim_int in_from_element)
{
	return (((in_from & 0xff) == in_from_element) ||
			(((in_from >> 8) & 0xff) == in_from_element) ||
			(((in_from >> 16) & 0xff) == in_from_element) ||
			(((in_from >> 24) & 0xff) == in_from_element));
}

SLIM_API void 
slim_std_memory_debug_set_notify_proc( SLIM_MemoryAllocFreeDebugNotifyProc in_proc )
{
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc) = in_proc;
}

void
slim_std_memory_debug_set_random_alloc_failure_proc(Slim_MemoryRandomAllocFailureProc in_proc)
{
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryRandomAllocFailureProc) = in_proc;
}

slim_bool slim_std_memory_debug_is_alloc_failure(void)
{
	Slim_MemoryRandomAllocFailureProc proc;
	SLIM_MEMORY_CHECKLOCATE;

	proc = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryRandomAllocFailureProc);

	return (proc != slim_nil) && ((*proc)());
}

struct TStdMemBlockCount_ {
	slim_word fFrom;
	slim_int fSize;
	slim_int fNum;
};
typedef struct TStdMemBlockCount_ TStdMemBlockCount;

#define SLIM_STD_MEMORY_MAX_COUNTBUF 256

static void
slim_std_memory_debugout_buf_append(TStdMemBlockCount *in_buf, slim_int *inout_used,
	slim_word in_from, slim_int in_size)
{
	slim_int used, i;
	TStdMemBlockCount *item;

	/* total */
	item = &in_buf[0];
	item->fNum++;
	item->fSize += in_size;

	used = *inout_used;
	for(i = 1, item = &in_buf[i]; i < used; i++, item++) {
		if (item->fFrom == in_from)
			break;
	}
	if (i < used) {
		/* found */
		item->fNum++;
		item->fSize += in_size;
	} else if (i < SLIM_STD_MEMORY_MAX_COUNTBUF) {
		item->fFrom = in_from;
		item->fNum = 1;
		item->fSize = in_size;
		used++;
		*inout_used = used;
	} else {
		/* omit */
	}
}

void
slim_std_memory_debugout_statistics(void)
{
	slim_byte *addr;
	TMemBlock *mp;
	TStdMemBlockCount *item, buf[SLIM_STD_MEMORY_MAX_COUNTBUF];
	TMemFragSpec *frag;
	slim_int used, type, i, size, free_frag_off, fragment_size, max_i, j, block, heap_blocks;
	slim_word from;
	slim_byte fragmap[SLIM_MEMORY_BSIZE];
	slim_char *name;

	buf[0].fFrom = 0;
	buf[0].fNum = 0;
	buf[0].fSize = 0;
	used = 1;
	heap_blocks = ((slim_byte *)SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapBreak) - (slim_byte *)SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapBase)) >> SLIM_MEMORY_BLOG;

	/* collect */
	for(block = 0; block < heap_blocks;) {
		addr = SLIM_MEMORY_B2A(block);
		mp = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapMap)[block];
		type = mp->uAllocBlock.fType;
		if (type < 0) {
			/* free block */
			block += mp->uFree.fSize;
		} else if (type == 0) {
			/* alloc block */
			from = mp->uAllocBlock.fFrom;
			size = mp->uAllocBlock.fSize;
			slim_std_memory_debugout_buf_append(&buf[0], &used, from, size * SLIM_MEMORY_BSIZE);
			block += size;
		} else {
			/* fragment */
			fragment_size = (1 << type);
			slim_memset(&fragmap[0], 1, sizeof(fragmap));
			/* All fragments after fToBeSplit are free */
			free_frag_off = mp->uAllocFrag.fToBeSplit;
			if (free_frag_off >= 0)
				slim_memset(&fragmap[free_frag_off / fragment_size], 0, (SLIM_MEMORY_BSIZE - free_frag_off) / fragment_size);
			/* Free fragment list entries are free */
			free_frag_off = mp->uAllocFrag.fFreeList;
			while (free_frag_off >= 0) {
				fragmap[free_frag_off / fragment_size] = 0;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
				SLIM_ASSERT(((TMemFragList*)(addr + free_frag_off))->fFragType == SLIM_MEMORY_FRAGTYPE_FREE);
#endif
				free_frag_off = ((TMemFragList*)(addr + free_frag_off))->fNext;
			}
			for (i = 0; i < SLIM_MEMORY_BSIZE / fragment_size; i++){
				if (fragmap[i]){
					frag = (TMemFragSpec *)(addr + fragment_size * i);
					from = frag->fFrom;
					size = fragment_size;
					slim_std_memory_debugout_buf_append(&buf[0], &used, from, size);
				}
			}
			block++;
		}
	}
	/* sort */
	for(i = 1; i < used - 1; i++) {
		max_i = i;
		for(j = i + 1; j < used; j++) {
			if (buf[max_i].fSize < buf[j].fSize)
				max_i = j;
		}
		if (max_i != i) {
			TStdMemBlockCount tmp;
			slim_memcpy(&tmp, &buf[max_i], sizeof(TStdMemBlockCount));
			slim_memcpy(&buf[max_i], &buf[i], sizeof(TStdMemBlockCount));
			slim_memcpy(&buf[i], &tmp, sizeof(TStdMemBlockCount));
		}
	}
	/* dump */
	for(i = used - 1; i >= 1; i--) {
		item = &buf[i];
		name = slim_std_memory_debug_from_name(item->fFrom);
		SLIM_DP(("size = %8d, num = %4d, from = %s", item->fSize, item->fNum, name));
	}
	item = &buf[0];
	SLIM_DP(("size = %8d, num = %4d, TOTAL", item->fSize, item->fNum));
}

#endif /* SLIM_CONFIG_MEMORY_DEBUG */

#if defined(SLIM_CONFIG_MULTITHREAD) || defined(SLIM_CONFIG_MEMORY_PROTECT_DEBUG)

slim_int
slim_std_handle_peek_int(slim_handle in_handle, slim_int in_offset)
{
	slim_byte *p;
	slim_int val;
	p = slim_std_handle_lock(in_handle);
	val = *(slim_int*)(p + in_offset);
	slim_std_handle_unlock(in_handle);
	return val;
}

slim_short
slim_std_handle_peek_short(slim_handle in_handle, slim_int in_offset)
{
	slim_byte *p;
	slim_short val;
	p = slim_std_handle_lock(in_handle);
	val = *(slim_short*)(p + in_offset);
	slim_std_handle_unlock(in_handle);
	return val;
}

slim_pix
slim_std_handle_peek_pix(slim_handle in_handle, slim_int in_offset)
{
	slim_byte *p;
	slim_pix val;
	p = slim_std_handle_lock(in_handle);
	val = *(slim_pix*)(p + in_offset);
	slim_std_handle_unlock(in_handle);
	return val;
}

slim_handle
slim_std_handle_peek_handle(slim_handle in_handle, slim_int in_offset)
{
	slim_byte *p;
	slim_handle val;
	p = slim_std_handle_lock(in_handle);
	val = *(slim_handle*)(p + in_offset);
	slim_std_handle_unlock(in_handle);
	return val;
}

slim_vhandle
slim_std_handle_peek_vhandle(slim_handle in_handle, slim_int in_offset)
{
	slim_byte *p;
	slim_vhandle val;
	p = slim_std_handle_lock(in_handle);
	val = *(slim_vhandle*)(p + in_offset);
	slim_std_handle_unlock(in_handle);
	return val;
}

void *
slim_std_handle_peek_ptr(slim_handle in_handle, slim_int in_offset)
{
	slim_byte *p;
	void *val;
	p = slim_std_handle_lock(in_handle);
	val = *(void**)(p + in_offset);
	slim_std_handle_unlock(in_handle);
	return val;
}

slim_opaque
slim_std_handle_peek_opaque(slim_handle in_handle, slim_int in_offset)
{
	slim_byte *p;
	slim_opaque val;
	p = slim_std_handle_lock(in_handle);
	val = *(slim_opaque*)(p + in_offset);
	slim_std_handle_unlock(in_handle);
	return val;
}

slim_int
slim_std_vhandle_peek_int(slim_vhandle in_vhandle, slim_int in_offset)
{
	slim_byte *p;
	slim_int val;
	p = slim_std_vhandle_lock(in_vhandle);
	val = *(slim_int*)(p + in_offset);
	slim_std_vhandle_unlock(in_vhandle);
	return val;
}

slim_short
slim_std_vhandle_peek_short(slim_vhandle in_vhandle, slim_int in_offset)
{
	slim_byte *p;
	slim_short val;
	p = slim_std_vhandle_lock(in_vhandle);
	val = *(slim_short*)(p + in_offset);
	slim_std_vhandle_unlock(in_vhandle);
	return val;
}

slim_pix
slim_std_vhandle_peek_pix(slim_vhandle in_vhandle, slim_int in_offset)
{
	slim_byte *p;
	slim_pix val;
	p = slim_std_vhandle_lock(in_vhandle);
	val = *(slim_pix*)(p + in_offset);
	slim_std_vhandle_unlock(in_vhandle);
	return val;
}

slim_handle
slim_std_vhandle_peek_handle(slim_vhandle in_vhandle, slim_int in_offset)
{
	slim_byte *p;
	slim_handle val;
	p = slim_std_vhandle_lock(in_vhandle);
	val = *(slim_handle*)(p + in_offset);
	slim_std_vhandle_unlock(in_vhandle);
	return val;
}

slim_vhandle
slim_std_vhandle_peek_vhandle(slim_vhandle in_vhandle, slim_int in_offset)
{
	slim_byte *p;
	slim_vhandle val;
	p = slim_std_vhandle_lock(in_vhandle);
	val = *(slim_vhandle*)(p + in_offset);
	slim_std_vhandle_unlock(in_vhandle);
	return val;
}

void *
slim_std_vhandle_peek_ptr(slim_vhandle in_vhandle, slim_int in_offset)
{
	slim_byte *p;
	void *val;
	p = slim_std_vhandle_lock(in_vhandle);
	val = *(void**)(p + in_offset);
	slim_std_vhandle_unlock(in_vhandle);
	return val;
}

slim_opaque
slim_std_vhandle_peek_opaque(slim_vhandle in_vhandle, slim_int in_offset)
{
	slim_byte *p;
	slim_opaque val;
	p = slim_std_vhandle_lock(in_vhandle);
	val = *(slim_opaque*)(p + in_offset);
	slim_std_vhandle_unlock(in_vhandle);
	return val;
}

#endif /* SLIM_CONFIG_MULTITHREAD || SLIM_CONFIG_MEMORY_PROTECT_DEBUG */

#if defined(SLIM_CONFIG_LOOM) && defined(SII_CONFIG_USE_SLIMMEMORY)
#include <sii/base.h>
#include <sii/peer_system.h>
#ifndef SLIM_CONFIG_SIIMEMORY_POLICY
#define SLIM_CONFIG_SIIMEMORY_POLICY (SLIM_FLAG_NONE | SLIM_MEMORY_DONOT_COMPACTION)
#endif

#ifndef SII_MEMORY_PEER_DP
#ifdef SLIM_CONFIG_DEBUG
#ifdef SLIM_CONFIG_NF4_MEMORY_DEBUG
#define SII_MEMORY_PEER_DP SLIM_DP
#else
#define SII_MEMORY_PEER_DP(a) ((void)0)
#endif
#else
#define SII_MEMORY_PEER_DP(a) ((void)0)
#endif
#endif /* !SII_MEMORY_PEER_DP */

void *
sii_peer_memory_alloc(sii_opaque in_context, sii_int in_size)
{
	void *p;

	SLIM_ENTER(sii_peer_memory_alloc);

	/* Do not call with 0. Because it cannot distinguish from allocated failure on a platform to return NULL. */
    SLIM_ASSERT(in_size > 0);

	slim_std_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;

#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
#endif
retry:
	p = slim_std_memory_alloc_block(in_size, SLIM_CONFIG_SIIMEMORY_POLICY);
	if (p == slim_nil) {
#ifdef SLIM_CONFIG_MEMORY_DEBUG
		if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCSIIMEMORY, slim_nil, p, in_size, 0, 0);
#endif
		if (slim_std_memory_invoke_new_handler(in_size))
			goto retry;
		goto failed;
	}
	slim_std_memory_lock_block(p, 1);
	slim_std_memory_check_overwrite(p, slim_true /* write*/);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_std_memory_block_set_from(p, SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom));
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_ALLOCSIIMEMORY, slim_nil, p, in_size, slim_std_memory_block_size(p),
				slim_std_memory_debug_from(p));
#endif
	slim_std_memory_mutex_unlock();
#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	p = (slim_byte *)p + SLIM_MEMORY_CHECKOW_BYTES;
#endif
	SII_MEMORY_PEER_DP(("[%dA> sz=%d, %08p", SLIM_RESOLVE_GLOBAL_VAR(gSlim_SIIAllocCount)++, in_size, p));
	return p;
failed:
	slim_std_memory_mutex_lock();
	SII_MEMORY_PEER_DP(("[%dA> sz=%d (failed)", SLIM_RESOLVE_GLOBAL_VAR(gSlim_SIIAllocCount)++, in_size));
	return sii_nil;
}

void *
sii_peer_memory_realloc(sii_opaque in_context, void *in_memory, sii_int in_size)
{
	void *p;
	slim_bool is_compact = slim_false;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_word from;
#endif
	
	SLIM_ENTER(slim_std_memory_realloc);
	if (in_memory == sii_nil) {
		SII_MEMORY_PEER_DP(("[%dR> sii realloc (size=%d): given pointer was nil, delegate to alloc.", SLIM_RESOLVE_GLOBAL_VAR(gSlim_SIIReallocCount)++, in_size));
		return sii_peer_memory_alloc(in_context, in_size);
	}

	slim_std_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;

	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
	in_memory = (slim_byte *)in_memory - SLIM_MEMORY_CHECKOW_BYTES;
	slim_std_memory_check_overwrite(in_memory, slim_false /* check */);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	from = slim_std_memory_block_from(in_memory);
#endif

 retry:
	slim_std_memory_lock_block(in_memory, -1);
	p = slim_std_memory_realloc_block(in_memory, in_size, SLIM_CONFIG_SIIMEMORY_POLICY);
	if (p) {
		slim_std_memory_lock_block(p, 1);
		slim_std_memory_check_overwrite(p, slim_true /* write*/);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
		slim_std_memory_block_set_from(p, from);
		if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc)) {
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_REALLOCSIIMEMORY, in_memory, p, in_size, slim_std_memory_block_size(p), 0);
		}
#endif
		p = (slim_byte *)p + SLIM_MEMORY_CHECKOW_BYTES;
	} else {
		slim_std_memory_lock_block(in_memory, 1);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
		if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc)) {
			(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(
				SLIM_MEMORY_DEBUGNOTIFY_REALLOCSIIMEMORY, in_memory, p, in_size, 0, 0);
		}
#endif
		if (!is_compact) {
			/* slim_std_memory_realloc_block() inhibits compaction */
			is_compact = slim_true;
			slim_std_memory_compact();
			goto retry;
		}
		if (slim_std_memory_invoke_new_handler(in_size))
			goto retry;
		goto failed;
	}
	slim_std_memory_mutex_unlock();
	SII_MEMORY_PEER_DP(("[%dR> sz=%d, %08p -> %08p", SLIM_RESOLVE_GLOBAL_VAR(gSlim_SIIReallocCount)++, in_size, in_memory, p));
	return p;
failed:
	slim_std_memory_mutex_unlock();
	SII_MEMORY_PEER_DP(("[%dR> sz=%d, %08p (failed)", SLIM_RESOLVE_GLOBAL_VAR(gSlim_SIIReallocCount)++, in_size, in_memory));
	return sii_nil;
}

void
sii_peer_memory_free(sii_opaque in_context, void *in_p)
{
    /* Do not call with NULL. Because it does nothing and such how to use causes confusion. */
    SLIM_ASSERT(in_p);

	SLIM_ENTER(sii_peer_memory_free);

	slim_std_memory_mutex_lock();
#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	in_p = (slim_byte *)in_p - SLIM_MEMORY_CHECKOW_BYTES;
#endif
	slim_std_memory_check_overwrite(in_p, slim_false /* check */);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc))(SLIM_MEMORY_DEBUGNOTIFY_FREESIIMEMORY, slim_nil, in_p, 0, 0, 0);
#endif
	slim_std_memory_lock_block(in_p, -1);
	slim_std_memory_free_block(in_p, slim_true);
	slim_std_memory_mutex_unlock();
	SII_MEMORY_PEER_DP(("[%dF> %08p", SLIM_RESOLVE_GLOBAL_VAR(gSlim_SIIFreeCount)++, in_p));
}

#ifdef SII_CONFIG_DEBUG
void *
sii_peer_memory_debug_alloc(sii_opaque in_context, sii_int in_size, char *in_filename, int in_lineno)
{
	return sii_peer_memory_alloc(in_context, in_size);
}

void *
sii_peer_memory_debug_realloc(sii_opaque in_context, void *in_p, sii_int in_size, char *in_filename, int in_lineno)
{
	return sii_peer_memory_realloc(in_context, in_p, (slim_int)in_size);
}

void
sii_peer_memory_debug_free(sii_opaque in_context, void *in_p, char *in_filename, int in_lineno)
{
	sii_peer_memory_free(in_context, in_p);
}
#endif /* SII_CONFIG_DEBUG */
#endif /* end SLIM_CONFIG_LOOM && SII_CONFIG_USE_SLIMMEMORY */

#else /* SLIM_CONFIG_MEMORY_STANDARD */

void slim_memory_file_is_empty(void){}

#endif /* SLIM_CONFIG_MEMORY_STANDARD */

/* SLIM_RESOLVE_GLOBAL_VAR(gSlim_ConsumptionMemory) */

/**
 *	consumption memory
**/

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG

TConsumptionMemory _gSlim_ConsumptionMemory;
TConsumptionMemoryTypes _gSlim_ConsumptionMemoryTypes;

slim_int _gSlim_ConsumptionMemoryReallocBlock = slim_false;
slim_int _gSlim_ConsumptionMemoryType = SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED;
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
slim_int _gSlim_ConsumptionMemoryPrevAllocatedMemory = 0;
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */

void slim_consumption_memory_init(slim_int in_len)
{
	slim_memset(&_gSlim_ConsumptionMemory, 0, sizeof(TConsumptionMemory));
	slim_memset(&_gSlim_ConsumptionMemoryTypes, 0, sizeof(TConsumptionMemoryTypes));

	_gSlim_ConsumptionMemoryReallocBlock = slim_false;
	_gSlim_ConsumptionMemoryType = SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED;
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	_gSlim_ConsumptionMemoryPrevAllocatedMemory = 0;
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */

	if (in_len > 0) {
		_gSlim_ConsumptionMemory.declaredMemory = in_len;
	} else {
		_gSlim_ConsumptionMemory.declaredMemory = -1;
	}
}

void slim_consumption_memory_alloc(slim_int in_size)
{
	if (_gSlim_ConsumptionMemoryReallocBlock == slim_true) {
		return;
	}
	
	_gSlim_ConsumptionMemory.allAllocCounter++;
	if (in_size <= 0) {
		_gSlim_ConsumptionMemory.errorCounter++;
		return;
	}
	_gSlim_ConsumptionMemory.allocatedMemory += in_size;
	_gSlim_ConsumptionMemory.allocatedCounter++;
}

void slim_consumption_memory_free(slim_int in_size)
{
	if (_gSlim_ConsumptionMemoryReallocBlock == slim_true) {
		return;
	}

	_gSlim_ConsumptionMemory.allFreeCounter++;
	if (in_size <= 0) {
		_gSlim_ConsumptionMemory.errorCounter++;
		return;
	}
	_gSlim_ConsumptionMemory.allocatedMemory -= in_size;
	_gSlim_ConsumptionMemory.allocatedCounter--;
}

void slim_consumption_memory_realloc(slim_int in_newSize, slim_int in_oldSize)
{
	_gSlim_ConsumptionMemoryReallocBlock = slim_false;
	_gSlim_ConsumptionMemory.allReallocCounter++;
	if ((in_newSize <= 0) || (in_oldSize <= 0)) {
		_gSlim_ConsumptionMemory.errorCounter++;
		return;
	}
	_gSlim_ConsumptionMemory.allocatedMemory += in_newSize - in_oldSize;
}

void slim_consumption_memory_realloc_block(void)
{
	_gSlim_ConsumptionMemoryReallocBlock = slim_true;
}

void slim_get_consumption_memory(TConsumptionMemory *out_consumptionMemory)
{
#ifdef SLIM_CONFIG_MOD_MEMORY
	slim_int total_bytes =  -1;
	slim_int longest_blocks = -1;

	slim_tank_memory_get_free_size(&total_bytes, &longest_blocks);
	
	_gSlim_ConsumptionMemory.tankTotalFreeWithoutHeaders = total_bytes;
	_gSlim_ConsumptionMemory.tankLongestBlocks = longest_blocks;
#else
	_gSlim_ConsumptionMemory.tankTotalFreeWithoutHeaders = -1;
	_gSlim_ConsumptionMemory.tankLongestBlocks = -1;
#endif /* SLIM_CONFIG_MOD_MEMORY */
	if (_gSlim_ConsumptionMemory.declaredMemory > 0) {
		_gSlim_ConsumptionMemory.totalFree = _gSlim_ConsumptionMemory.declaredMemory - _gSlim_ConsumptionMemory.allocatedMemory;
	} else {
		_gSlim_ConsumptionMemory.totalFree = -1;
	}
	slim_memcpy(out_consumptionMemory, &_gSlim_ConsumptionMemory, sizeof(TConsumptionMemory));
}

void slim_get_consumption_memory_types(TConsumptionMemoryTypes *out_consumptionMemorytypes)
{
	slim_memcpy(out_consumptionMemorytypes, &_gSlim_ConsumptionMemoryTypes, sizeof(TConsumptionMemoryTypes));
}

void slim_display_consumption_memory(void)
{
	TConsumptionMemory consumptionMemory;
	slim_get_consumption_memory(&consumptionMemory);

	SLIM_MEM_DP(("\n\n\n   --- === #### DISPLAY MEMORY CONSUMPTION ### === ---"));
	SLIM_MEM_DP(("========= ========= ========= ========= ========= ========= ========= ========="));
	SLIM_MEM_DP(("Declared Memory = %d", consumptionMemory.declaredMemory));
	SLIM_MEM_DP(("Allocated Memory = %d", consumptionMemory.allocatedMemory));
	SLIM_MEM_DP(("Allocated Counter = %d", consumptionMemory.allocatedCounter));
	SLIM_MEM_DP(("All Alloc Counter = %d", consumptionMemory.allAllocCounter));
	SLIM_MEM_DP(("All Free Counter = %d", consumptionMemory.allFreeCounter));
	SLIM_MEM_DP(("All Realloc Counter = %d", consumptionMemory.allReallocCounter));
	SLIM_MEM_DP(("Error Counter = %d", consumptionMemory.errorCounter));
	SLIM_MEM_DP(("Total Free = %d", consumptionMemory.totalFree));
#ifdef SLIM_CONFIG_MOD_MEMORY
	SLIM_MEM_DP(("--------- --------- --------- --------- --------- --------- --------- ---------"));
	SLIM_MEM_DP(("TANK Total Free Without Headers = %d", consumptionMemory.tankTotalFreeWithoutHeaders));
	SLIM_MEM_DP(("TANK Longest Block = %d", consumptionMemory.tankLongestBlocks));
#endif /* SLIM_CONFIG_MOD_MEMORY */
	SLIM_MEM_DP(("========= ========= ========= ========= ========= ========= ========= =========\n"));
}


#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
slim_int slim_consumption_memory_type(slim_int type)
{
	slim_int balance = _gSlim_ConsumptionMemory.allocatedMemory - _gSlim_ConsumptionMemoryPrevAllocatedMemory;
	slim_int test = 0;

	
	if (type > 0) {
		_gSlim_ConsumptionMemoryPrevAllocatedMemory = _gSlim_ConsumptionMemory.allocatedMemory;
	} else switch(_gSlim_ConsumptionMemoryType) {
		case SLIM_CONSUMPTION_MEMORY_TYPE_PIXMAP:
			_gSlim_ConsumptionMemoryTypes.pixmap += balance;
			break;
		case SLIM_CONSUMPTION_MEMORY_TYPE_CONTENT:
			_gSlim_ConsumptionMemoryTypes.content += balance;
			break;
		case SLIM_CONSUMPTION_MEMORY_TYPE_JSENGINE:
			_gSlim_ConsumptionMemoryTypes.jsEngine += balance;
			break;
		case SLIM_CONSUMPTION_MEMORY_TYPE_LAYOUTENGINE:
			_gSlim_ConsumptionMemoryTypes.layoutEngine += balance;
			break;
		default:
			break;
	} /* end of switch */

	_gSlim_ConsumptionMemoryType = type;
	return 0; /* ALWAYS MUST RETURN 0 !!! */
}
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */
