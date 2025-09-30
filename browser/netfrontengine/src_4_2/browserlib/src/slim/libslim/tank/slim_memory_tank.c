/*
	slim_memory_tank.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/private/tank/mem_rslv.h>

#ifdef SLIM_CONFIG_MOD_MEMORY

/*
 * SLIM_TANK_DECOMPACT_DEBUG is to test Tank_DeCompactForMptrEntry.
 * SLIM_TANK_DECOMPACT_DEBUG is used locally in slim_memory_tank.c
 */
/* #define SLIM_TANK_DECOMPACT_DEBUG */

#ifdef SLIM_TANK_DECOMPACT_DEBUG
	#undef SLIM_MEMORY_DEF_MPTRBLKS
	#define SLIM_MEMORY_DEF_MPTRBLKS 2
	slim_int gDebug_AllocMptrblkCounter = 0; /* Ugh!:global */
#endif /* defined(SLIM_TANK_DECOMPACT_DEBUG) */

#ifdef WIN32
	/*
	 * Print SLIM_CONFIG_... information when compiled ONLY in WIN32.
	 * N.B. This is temporarily. Delete WIN32 section soon.
	 */
	/* Config symbols. */
	#ifdef SLIM_CONFIG_MEMNODE_DEBUG
		#pragma message("SLIM_CONFIG_MEMNODE_DEBUG is defined.")
	#endif /* SLIM_CONFIG_MEMNODE_DEBUG */
	#ifdef SLIM_CONFIG_POINTER_MEMNODE
		#pragma message("SLIM_CONFIG_POINTER_MEMNODE is defined.")
	#endif /* SLIM_CONFIG_POINTER_MEMNODE */
	#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
		#pragma message("SLIM_CONFIG_MEMORY_CHECKOW_DEBUG is defined.")
	#endif /* defined(SLIM_CONFIG_MEMORY_CHECKOW_DEBUG) */
	#ifdef SLIM_CONFIG_MEMORY_DEBUG
		#pragma message("SLIM_CONFIG_MEMORY_DEBUG is defined.")
	#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */
	#ifdef SLIM_CONFIG_DEBUG
		#pragma message("SLIM_CONFIG_DEBUG is defined.")
	#endif /* defined(SLIM_CONFIG_DEBUG) */
	#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
		#pragma message("SLIM_CONFIG_MEMORY_PROTECT_DEBUG is defined.")
	#endif /* defined(SLIM_CONFIG_MEMORY_PROTECT_DEBUG) */
	#ifdef SLIM_CONFIG_MULTITHREAD
		#pragma message("SLIM_CONFIG_MULTITHREAD is defined.")
	#endif /* defined(SLIM_CONFIG_MULTITHREAD) */
	/*
	 * Local.
	 */
	#ifdef SLIM_TANK_VERIFY
		#pragma message("SLIM_TANK_VERIFY is defined.")
	#endif /* defined(SLIM_TANK_VERIFY) */
	#ifdef SLIM_TANK_DECOMPACT_DEBUG
		#pragma message("SLIM_TANK_DECOMPACT_DEBUG is defined.")
	#endif /* defined(SLIM_TANK_DECOMPACT_DEBUG) */
#endif /* defined(_WIN32) */

/* TTank_free_block */
#define SLIM_TANK_PURGE_NONE 						0x00 /* must be false */
#define SLIM_TANK_PURGE_INIT_HEAP					0xE0
#define SLIM_TANK_PURGE_FREE_BLOCK_RECURSE			0xE1
#define SLIM_TANK_PURGE_REALLOC_BLOCK_FRAGMENT		0xE2
#define SLIM_TANK_PURGE_REALLOC_BLOCK_FREE			0xE3
#define SLIM_TANK_PURGE_REALLOC_BLOCK_NEWFRAG		0xE4
#define SLIM_TANK_PURGE_FREE_MPTR					0xE5
#define SLIM_TANK_PURGE_HANDLE_SPAREALLOC_X			0xE6
#define SLIM_TANK_PURGE_MEMORY_SPAREALLOC			0xE7
#define SLIM_TANK_PURGE_MEMORY_FREE					0xE8
#define SLIM_TANK_PURGE_MEM_REALLOC_INTERTANK		0xE9
#define SLIM_TANK_PURGE_MEM_REALLOC_EXTEND			0xEA
#define SLIM_TANK_PURGE_HANDLE_FREE					0xEB
#define SLIM_TANK_PURGE_VHANDLE_FREE				0xEC
#define SLIM_TANK_PURGE_VHANDLE_REALLOC_INTERTANK	0xED
#define SLIM_TANK_PURGE_VHANDLE_REALLOC_EXTEND		0xEE
#define SLIM_TANK_PURGE_INTERTANKCOMPACT			0xEF
#define SLIM_TANK_PURGE_DECOMPACT_FOR_MPTRENTRY		0xF0

/* TTank class method. */
static TTank *Tank_CreateByArea(void *in_start, slim_int in_len, slim_bool in_main_tank, slim_bool in_free_heap_on_destroy);
static TTank *Tank_CreateByLength(slim_int in_len);
static void Tank_Destroy(TTank *in_tank);
static void **Tank_alloc_mptr_entry(TTank *main_tank, slim_int *out_block);
static void Tank_free_mptr_entry(TTank *main_tank, void **in_mptr, slim_int block);
static void Tank_CompactAllTanks(TTank *main_tank);
static void Tank_DetachAllDetachableSubTanks(TTank *main_tank);

/* TTank instance method. */
static slim_bool TTank_Attach(TTank *self, slim_bool in_main_tank, slim_bool in_free_heap_on_destroy);
static void TTank_Detach(TTank *self);
static slim_bool TTank_IsDetachable(TTank *self);
static void TTank_Compact(TTank *self, TTank *main_tank);
static slim_bool TTank_init_heap(TTank *self, void *in_addr, slim_int in_len, slim_bool in_main_tank, slim_int in_area_bytes);
static void TTank_init_mptr(TTank *self, slim_bool in_main_tank);
static slim_int TTank_block_size(TTank *self, void *in_addr, slim_int block);
static slim_handle TTank_handle_sparealloc_x(TTank *self, slim_int in_size, slim_int in_spare_blocks, slim_bool in_clear);
static void *TTank_memory_sparealloc(TTank *self, TTank *main_tank, slim_int in_size, slim_int in_spare_blocks, slim_int *out_block);
static slim_word TTank_debug_from(TTank *self, void *in_addr);
static slim_bool TTank_IsLocked(TTank *self, void *in_addr, slim_int in_block);

/* Utilities. */
static TTank *Tank_MemoryToTank(void *in_memory);
static TTank *Tank_ExtendSubTank(slim_int in_size);
static void Tank_InterTankCompact(void);
static slim_bool Tank_DeCompactForMptrEntry(TTank *main_tank);

#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
#error "TODO: SLIM_CONFIG_MEMORY_PROTECT_DEBUG is not supported yet in tank memory."
#endif /* SLIM_CONFIG_MEMORY_PROTECT_DEBUG */

/* Debug. */
#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	static void slim_tank_memory_check_overwrite(void *in_addr, slim_bool in_write);
	#define SLIM_MEMORY_CHECK_OVERWRITE_WRITE(p) slim_tank_memory_check_overwrite((p), slim_true /* write */)
	#define SLIM_MEMORY_CHECK_OVERWRITE_CHECK(p) slim_tank_memory_check_overwrite((p), slim_false /* check */)
#else /* !defined(SLIM_CONFIG_MEMORY_CHECKOW_DEBUG) */
	#define SLIM_MEMORY_CHECK_OVERWRITE_WRITE(p) ((void)0)
	#define SLIM_MEMORY_CHECK_OVERWRITE_CHECK(p) ((void)0)
#endif /* !defined(SLIM_CONFIG_MEMORY_CHECKOW_DEBUG) */

#ifdef SLIM_CONFIG_MEMORY_DEBUG
static slim_int slim_tank_memory_block_size(void *in_addr);
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */

/*
 * SLIM_TANK_NOTIFY enables local notification.
 * If on, GUI debug is disabled.
 * N.B. This is TANK module local.
 */
/* #define SLIM_TANK_NOTIFY */

#ifdef SLIM_TANK_NOTIFY
static void slim_tank_memory_debug_notify(slim_int in_code, void *in_addr1, void *in_addr2, slim_int in_sz1, slim_int in_sz2, slim_word in_from, void *in_tank1, void *in_tank2);
#endif /* defined(SLIM_TANK_NOTIFY) */

/*
 * Every tank must be larger than SLIM_TANK_MIN_BLOCKS.
 */
#define SLIM_TANK_MIN_BLOCKS (8)

static slim_bool
TTank_init_heap(TTank *self, void *in_addr, slim_int in_len, slim_bool in_main_tank, slim_int in_area_bytes)
{
	slim_byte *p;
	slim_byte *q;
	slim_int heap_blocks;
	slim_int map_blocks;
	slim_int first_block;
	slim_int i;

	SLIM_ENTER(TTank_init_heap);

#ifdef SLIM_TANK_VERIFY
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	/* Fill the heap area with garbage. */
	slim_memset(in_addr, SLIM_TANK_PURGE_INIT_HEAP, in_len);
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */
#endif /* defined(SLIM_TANK_VERIFY) */

	/* makes parameters page-aligned */
	self->fHeapNonAlignedAddress = in_addr; /* to free later */
	self->fTankAreaBytes = in_area_bytes;
	self->fHeapBase = SLIM_ROUNDUP_A_P2(in_addr, SLIM_MEMORY_BSIZE);
	self->fHeapBreak = SLIM_ROUNDDOWN_A_P2((slim_byte *)in_addr + in_len, SLIM_MEMORY_BSIZE);

	/* initialize activity map */
	p = self->fHeapBase;
	q = self->fHeapBreak;
	if (q <= p) {
		return slim_false;
	}
	
	heap_blocks = (q - p) >> SLIM_MEMORY_BLOG;
	map_blocks = SLIM_ROUNDUP_P2((heap_blocks + 1) * sizeof(TMemBlock), SLIM_MEMORY_BSIZE) >> SLIM_MEMORY_BLOG;
	self->fHeapMap = self->fHeapBase;
	self->fHeapMap++;	/* fHeapMap[-1] is sentinel */
	first_block = map_blocks;
	if (heap_blocks < SLIM_TANK_MIN_BLOCKS) {
		/* SLIM_DP(("Given area is too small.")); */
		return slim_false;
	}

#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
	slim_tank_memory_protect_block(self->fHeapBase, SLIM_MEMORY_BSIZE * map_blocks, slim_true);
#endif /* defined(SLIM_CONFIG_MEMORY_PROTECT_DEBUG) */

	self->fHeapMap[-1].uFree.fType = -1;
	self->fHeapMap[-1].uFree.fSize = 0;
	self->fHeapMap[-1].uFree.fCompactHint = 0; /* hs */
	self->fHeapMap[-1].uFree.fNext = first_block;
	self->fHeapMap[-1].uFree.fPrev = first_block;
	self->fHeapMap[0].uAllocBlock.fType = 0;
	self->fHeapMap[0].uAllocBlock.fSize = (slim_short)map_blocks;
	self->fHeapMap[0].uAllocBlock.fLockCount = 1;

	SLIM_TANK_ON_MEMORY_DEBUG(self->fHeapMap[0].uAllocBlock.fFrom = SLIM_MEMORY_FROM_HEADER);
	self->fHeapMap[first_block].uFree.fType = -1;
	self->fHeapMap[first_block].uFree.fSize = (slim_short)(heap_blocks - map_blocks);
	self->fHeapMap[first_block].uFree.fCompactHint = 0; /* hs */
	self->fHeapMap[first_block].uFree.fNext = -1;
	self->fHeapMap[first_block].uFree.fPrev = -1;
	for (i = 0; i < SLIM_MEMORY_BLOG; i++){
		self->fFragBlk[i] = -1;
		self->fCurFragBlk[i] = -1;
	}
	self->fRemainingBlocks = self->fHeapMap[first_block].uFree.fSize;
	self->fBlocks = self->fRemainingBlocks;

	SLIM_MEMORY_DEBUGNOTIFY(INITHEAP,
		self->fHeapBase,
		(slim_byte *)self->fHeapBase + (map_blocks << SLIM_MEMORY_BLOG),
		heap_blocks,
		SLIM_MEMORY_BSIZE,
		SLIM_MEMORY_FROM_HEADER,
		self,
		slim_nil
	);

	SLIM_DP(("Given memory area [%08X--%08X] is rounded to [%08X--%08X] (%d blocks of %d bytes)",
		in_addr,
		(slim_byte *)in_addr + in_len,
		self->fHeapBase,
		self->fHeapBreak,
		heap_blocks,
		SLIM_MEMORY_BSIZE));
	SLIM_DP(("First %d blocks (%d bytes; %d.%02d %%) are used to manage memory allocation.",
		map_blocks,
		map_blocks << SLIM_MEMORY_BLOG,
		map_blocks * 100 / heap_blocks,
		map_blocks * 10000 / heap_blocks % 100));
	SLIM_DP(("%d K bytes free for %s [%08X].",
		((heap_blocks - map_blocks) << SLIM_MEMORY_BLOG) / 1024,
		in_main_tank ? SLIM_T("the MainTank") : SLIM_T("a SubTank"),
		self));
	return slim_true;
}

static void
TTank_fini_heap(TTank *in_tank, slim_bool in_main_tank)
{
	SLIM_ASSERT(in_tank->fTankAreaBytes > 0);

	if (in_tank->fFreeHeapOnDestroy) {
		TTankPeerProcs *peers = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankPeerProcs);
		TankPeerFreeProc freeProc = peers->fTankPeerFreeProc;
		SLIM_ASSERT(peers);
		SLIM_ASSERT(freeProc);
		SLIM_ASSERT(in_tank->fHeapNonAlignedAddress);
		(*freeProc)(in_tank->fHeapNonAlignedAddress);
	}
}

static void *
TTank_alloc_block(TTank *self, TTank *main_tank, slim_int in_bytes, slim_int in_flag, slim_int *out_block)
{
	slim_int block;
	TMemBlock *mp;
	slim_byte *p;
	slim_bool is_compact = (in_flag & SLIM_MEMORY_DONOT_COMPACTION);

	SLIM_ENTER(TTank_alloc_block);
	/* SLIM_TANK_VERIFY_TANK(self); */

#ifdef SLIM_CONFIG_MEMORY_DEBUG
	/* for debug, random alloc failure */
	if (slim_tank_memory_debug_is_alloc_failure() && !is_compact) {
		return slim_nil;
	}
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */

	/* The algolithm of this allocater cannot handle the request of block whose size is zero */
	if (in_bytes < 0){
		return slim_nil;
	} else if (in_bytes == 0) {
		in_bytes = 1;
	}

	/* determine the request is for block or fragment */
	if (in_bytes + SLIM_MEMORY_FRAGSPEC_SIZE > SLIM_MEMORY_BSIZE / 2){
		/* normal block request */
		slim_int want_blocks, found_blocks, block2;
		TMemBlock *mp2;
		TMemBlock *mp_tail;

		want_blocks = SLIM_HOWMANY(in_bytes, SLIM_MEMORY_BSIZE);
		if (self->fRemainingBlocks < want_blocks) {
			/* SLIM_DP(("Skip unnecessary compaction (remain = %d, required = %d)", self->fRemainingBlocks, want_blocks)); */
			return slim_nil;
		}
		/* suppose only normal block can be compacted, fragment block cannot be compacted */
	retry_after_compaction:
		if (in_flag & SLIM_MEMORY_HIGH){
			/* search around free block from higher address to lower */
			block = self->fHeapMap[-1].uFree.fPrev;
			while (block != -1){
				mp = &self->fHeapMap[block];
				SLIM_TANK_VERIFY_MEMBLOCK(self, mp);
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
						mp = &self->fHeapMap[block];
						/* Do not SLIM_TANK_VERIFY_MEMBLOCK(self, mp); here. fix member later (hs). */
						/* no need to update search index */
						goto block_allocate_success;
					}
				}
				block = mp->uFree.fPrev;
			}
			/* not found, go through */
		}else{
			/* search around free block from lower address to higher */
			block = self->fHeapMap[-1].uFree.fNext;
			while (block != -1){
				mp = &self->fHeapMap[block];
				SLIM_TANK_VERIFY_MEMBLOCK(self, mp);
				found_blocks = mp->uFree.fSize;
				if (found_blocks >= want_blocks){
					/* found */
					/* divide the free block into an allocated block and a new (smaller) free block */
					if (found_blocks == want_blocks){
						goto fit_block_allocate_success;
					}else{
						/* make the latter half of the block a new free block and update the free list */
						block2 = block + want_blocks;
						mp2 = &self->fHeapMap[block2];
						mp2->uFree.fType = -1;
						mp2->uFree.fSize = (slim_short)(found_blocks - want_blocks);
						mp2->uFree.fCompactHint = 0; /* hs */
						mp2->uFree.fNext = mp->uFree.fNext;
						mp2->uFree.fPrev = mp->uFree.fPrev;
						self->fHeapMap[mp->uFree.fPrev].uFree.fNext = block2;
						self->fHeapMap[mp->uFree.fNext].uFree.fPrev = block2;
						SLIM_TANK_VERIFY_MEMBLOCK(self, mp);
						SLIM_TANK_VERIFY_MEMBLOCK(self, mp2);
						goto block_allocate_success;
					}
				}
				block = mp->uFree.fNext;
			}
			/* not found, go through */
		}
		/* try to compact memory, if memory is not compact */
		if (is_compact) {
			return slim_nil;
		}
		is_compact = slim_true;
		Tank_CompactAllTanks(main_tank);
		goto retry_after_compaction;
		
	fit_block_allocate_success:
		/* no need to divide, just delete the block from the free list */
		self->fHeapMap[mp->uFree.fPrev].uFree.fNext = mp->uFree.fNext;
		self->fHeapMap[mp->uFree.fNext].uFree.fPrev = mp->uFree.fPrev;
	block_allocate_success:
		/* update allocated block information */
		mp->uAllocBlock.fType = 0;
		mp->uAllocBlock.fSize = (slim_short)want_blocks;
		mp->uAllocBlock.fLockCount = 0;
		SLIM_TANK_ON_MEMORY_DEBUG(mp->uAllocBlock.fFrom = SLIM_FROM_ANON);
		/* set block size at tail (information for compaction) */
		/* mp_tail is tail of allocated blocks */
		mp_tail = mp + want_blocks - 1;
		mp_tail->uAllocBlock.fType = 0;
		mp_tail->uAllocBlock.fSize = (slim_short)want_blocks;
		/* mp is valid after mp_tail is updated */
		SLIM_TANK_VERIFY_MEMBLOCK(self, mp);
		self->fRemainingBlocks -= want_blocks;
		*out_block = block;

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
		slim_consumption_memory_alloc(want_blocks << SLIM_MEMORY_BLOG);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

		return TTank_B2A(self, block);
	}else{
		/* fragment request */
		slim_int frag_block_num, frag_size, log2;
		slim_byte *frag_block;
		TMemBlock *frag_block_mp;
		slim_short free_frag_off;
		TMemFragSpec *mspec;

		/* make space for memory specification */
		in_bytes += SLIM_MEMORY_FRAGSPEC_SIZE;
		/* and a fragment must be larger than the size of the structure TMemFragList */
		if (in_bytes < SLIM_MAX(sizeof(TMemFragList), SLIM_CONFIG_CC_STRUCTALIGN)) {
			in_bytes = SLIM_MAX(sizeof(TMemFragList), SLIM_CONFIG_CC_STRUCTALIGN);
		}
		log2 = 1;
		in_bytes--;
		while ((in_bytes >>= 1) != 0) {
			log2++;
		}
		frag_size = 1 << log2;
		/* check if the requested size of fragement is linked in the corresponding free fragment list */
		frag_block_num = self->fCurFragBlk[log2];
		while (frag_block_num >= 0) {
			frag_block_mp = &self->fHeapMap[frag_block_num];
			SLIM_ASSERT(frag_block_mp->uAllocBlock.fType == log2);
			/* there may be free space to be split into fragments */
			free_frag_off = frag_block_mp->uAllocFrag.fToBeSplit;
			if (free_frag_off >= 0) {
				SLIM_ASSERT((free_frag_off & (frag_size - 1)) == 0);
				frag_block = TTank_B2A(self, frag_block_num);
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
				frag_block = TTank_B2A(self, frag_block_num);
				frag_block += free_frag_off;
				SLIM_TANK_ON_MEMORY_DEBUG(SLIM_ASSERT(((TMemFragList*)frag_block)->fFragType == SLIM_MEMORY_FRAGTYPE_FREE));
				SLIM_ASSERT(((TMemFragList*)frag_block)->fNext < 0 || (((TMemFragList*)frag_block)->fNext & (frag_size - 1)) == 0);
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
			mspec = (TMemFragSpec *)frag_block;
			mspec->fLockCount = 0;
			SLIM_TANK_ON_MEMORY_DEBUG(mspec->fFrom = SLIM_FROM_ANON);
			self->fCurFragBlk[log2] = frag_block_num;
			*out_block = frag_block_num;

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
			slim_consumption_memory_alloc(frag_size);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

			return (slim_byte *)frag_block + SLIM_MEMORY_FRAGSPEC_SIZE;
		}
		/* no free fragment is found */
		/* allocate a new block of one page */
		p = TTank_alloc_block(self, main_tank, SLIM_MEMORY_BSIZE, SLIM_MEMORY_HIGH, &block);
		if (p == slim_nil) {
			return slim_nil;
		}
		/* chain new fragment block to fragment block list, bigger block number first */
		mp = &self->fHeapMap[block];
		SLIM_TANK_VERIFY_MEMBLOCK(self, mp);
		frag_block_num = self->fFragBlk[log2];
		if (block > frag_block_num) {
			/* this block is the first fragment block. if there is no fragment block, frag_block_num == -1 */
			mp->uAllocFrag.fNext = frag_block_num;
			self->fFragBlk[log2] = block;
		} else {
			/* insert into the fragment block list */
			while (self->fHeapMap[frag_block_num].uAllocFrag.fNext > block) {
				frag_block_num = self->fHeapMap[frag_block_num].uAllocFrag.fNext;
			}
			mp->uAllocFrag.fNext = self->fHeapMap[frag_block_num].uAllocFrag.fNext;
			self->fHeapMap[frag_block_num].uAllocFrag.fNext = block;
		}
		
		self->fCurFragBlk[log2] = block;
		/* mark as free space to be split */
		mp->uAllocFrag.fToBeSplit = (slim_short)frag_size;
		mp->uAllocFrag.fFreeList = -1;
		mp->uAllocFrag.fType = (slim_short)log2;
		mp->uAllocFrag.fFree = (slim_short)((SLIM_MEMORY_BSIZE >> log2) - 1);
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
		slim_tank_memory_protect_block(p, SLIM_MEMORY_BSIZE, slim_true);
#endif /* defined(SLIM_CONFIG_MEMORY_PROTECT_DEBUG) */
		mspec = (TMemFragSpec *)p;
		mspec->fLockCount = 0;
		SLIM_TANK_ON_MEMORY_DEBUG(mspec->fFrom = SLIM_FROM_ANON);
		SLIM_TANK_VERIFY_MEMBLOCK(self, mp);
		*out_block = block;

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
		slim_consumption_memory_alloc(frag_size);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

		return p + SLIM_MEMORY_FRAGSPEC_SIZE;
	}
}

static void
TTank_free_block(TTank *self, void *in_addr, slim_int in_purge_byte, slim_int block)
{
	slim_int type, i, next_block;
	TMemBlock *mp;
	TMemFragList *frag;
	
	SLIM_ENTER(TTank_free_block);

	/* free-ing nil pointer makes no effect */
	if (in_addr == slim_nil) {
		return;
	}

	mp = &self->fHeapMap[block];
	SLIM_TANK_VERIFY_MEMBLOCK(self, mp);
	type = mp->uAllocBlock.fType;

	if (type == 0){
		/* normal block */
		/* For safety, free the block even if it is still locked. */
		SLIM_ASSERT(mp->uAllocBlock.fLockCount == 0);
		/*
		 * search the previous free block,
		 * to which freed block(s) can be jointed,
		 * or after which freed block(s) can be inserted
		 */
		self->fRemainingBlocks += mp->uAllocBlock.fSize;

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
		slim_consumption_memory_free(mp->uAllocBlock.fSize << SLIM_MEMORY_BLOG);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

		mp->uFree.fType = -1;
		i = -1;
		while (next_block = self->fHeapMap[i].uFree.fNext, (next_block < block && 0 <= next_block)) {
			i = next_block;
		}
		/* return the block to the free list */
		if (i + self->fHeapMap[i].uFree.fSize == block){
			/* the previous free block is immediately previous. concatenate them */
			self->fHeapMap[i].uFree.fSize = (slim_short)(self->fHeapMap[i].uFree.fSize + mp->uAllocBlock.fSize);
			block = i;
			mp = &self->fHeapMap[block];
			SLIM_TANK_VERIFY_MEMBLOCK(self, mp);
		}else{
			/* just insert the block into the free list */
			mp->uFree.fSize = mp->uAllocBlock.fSize;
			/* mp->uFree.fCompactHint = 0; *//* hs */
			mp->uFree.fPrev = i;
			mp->uFree.fNext = self->fHeapMap[i].uFree.fNext;
			self->fHeapMap[i].uFree.fNext = block;
			self->fHeapMap[mp->uFree.fNext].uFree.fPrev = block;
			SLIM_TANK_VERIFY_MEMBLOCK(self, mp);
		}
		if (block + mp->uFree.fSize == mp->uFree.fNext){
			/* the next free block is immediately next. concatenate them */
			mp->uFree.fSize = (slim_short)(mp->uFree.fSize + self->fHeapMap[mp->uFree.fNext].uFree.fSize);
			mp->uFree.fNext = self->fHeapMap[mp->uFree.fNext].uFree.fNext;
			self->fHeapMap[mp->uFree.fNext].uFree.fPrev = block;
			SLIM_TANK_VERIFY_MEMBLOCK(self, mp);
		}
#ifdef SLIM_CONFIG_MEMORY_DEBUG
		if (in_purge_byte) {
			slim_memset(in_addr, in_purge_byte, SLIM_MEMORY_BSIZE); /* SLIM_MEMORY_PURGEBYTE */
		}
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */
	}else{
		/* fragment */
		frag = (TMemFragList *)((slim_byte *)in_addr - SLIM_MEMORY_FRAGSPEC_SIZE);
		/* For safety, free the fragment even if it is still locked. */
		SLIM_ASSERT(((TMemFragSpec *)frag)->fLockCount == 0);
		SLIM_ASSERT(type > 0);

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
		slim_consumption_memory_free(1 << type);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

#ifdef SLIM_CONFIG_MEMORY_DEBUG
		if (in_purge_byte) {
			slim_memset(frag, in_purge_byte, (1 << type)); /* SLIM_MEMORY_PURGEBYTE */
		}
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */
		SLIM_TANK_ON_MEMORY_DEBUG(((TMemFragSpec *)frag)->fFrom = SLIM_MEMORY_FROM_FREED);
		/* check this fragment is the last used fragment or not */
		mp->uAllocFrag.fFree++;
		if (mp->uAllocFrag.fFree == (SLIM_MEMORY_BSIZE >> type)) {
			slim_int frag_block, next_block;
			frag_block = self->fFragBlk[type];
			if (frag_block == block) {
				/* all the fragments in the block are free. free the block */
				self->fFragBlk[type] = mp->uAllocFrag.fNext;
			} else {
				/* remove the fragments from the fragment block list */
				for (;;) {
					SLIM_ASSERT(frag_block >= 0);
					next_block = self->fHeapMap[frag_block].uAllocFrag.fNext;
					if (next_block == block) {
						break;
					}
					frag_block = next_block;
				}
				self->fHeapMap[frag_block].uAllocFrag.fNext = mp->uAllocFrag.fNext;
			}
			/* make the block to the normal allocated block to call TTank_free_block() */
			mp->uAllocBlock.fType = 0;
			mp->uAllocBlock.fSize = 1;
			mp->uAllocBlock.fLockCount = 0;
			TTank_free_block(self, TTank_B2A(self, block), SLIM_TANK_PURGE_FREE_BLOCK_RECURSE, block);
			self->fCurFragBlk[type] = self->fFragBlk[type];
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
			slim_tank_memory_protect_block(TTank_B2A(self, block), SLIM_MEMORY_BSIZE, slim_false);
#endif /* defined(SLIM_CONFIG_MEMORY_PROTECT_DEBUG) */
			SLIM_TANK_VERIFY_MEMBLOCK(self, mp);
		} else {
			/* there are some used fragment, maintain free list */
			SLIM_ASSERT(mp->uAllocFrag.fFreeList < 0 ||
						(mp->uAllocFrag.fFreeList & ((1 << type) - 1)) == 0);
			SLIM_TANK_ON_MEMORY_DEBUG(frag->fFragType = (slim_half)SLIM_MEMORY_FRAGTYPE_FREE);
			frag->fNext = mp->uAllocFrag.fFreeList;
			mp->uAllocFrag.fFreeList = (slim_short)(SLIM_POSITIVE_MOD_P2(frag, SLIM_MEMORY_BSIZE));
			SLIM_ASSERT((mp->uAllocFrag.fFreeList & ((1 << type) - 1)) == 0);
			if (block > self->fCurFragBlk[type]) {
				self->fCurFragBlk[type] = block;
			}
			SLIM_TANK_VERIFY_MEMBLOCK(self, mp);
		}
	}
}

/* helper funtion of TTank_realloc_block() */
static void
TTank_restore_block(TTank *self, slim_int in_block, slim_int in_blocks)
{
	TMemBlock *mp;
	TMemBlock *mp_tail;
	slim_int i, forw_size, back_size, prev_free, next_free;

	/* find free block which contan block to be restored */
	i = self->fHeapMap[-1].uFree.fNext; SLIM_ASSERT(i <= in_block);
	while (i + self->fHeapMap[i].uFree.fSize <= in_block) {
		i = self->fHeapMap[i].uFree.fNext;
		SLIM_TANK_VERIFY_ASSERT_BLOCKNUMBER(self, i);
	}
	SLIM_ASSERT(i <= in_block);
	mp = &self->fHeapMap[i];
	SLIM_TANK_VERIFY_MEMBLOCK(self, mp);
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
		mp = &self->fHeapMap[in_block];
		prev_free = i;
	}else{
		/* there is no free blocks before in_block */
		self->fHeapMap[mp->uFree.fPrev].uFree.fNext = next_free;
		self->fHeapMap[mp->uFree.fNext].uFree.fPrev = prev_free = mp->uFree.fPrev;
	}
	mp->uAllocBlock.fType = 0;
	mp->uAllocBlock.fSize = (slim_short)in_blocks;
	mp->uAllocBlock.fLockCount = 0;
	SLIM_TANK_ON_MEMORY_DEBUG(mp->uAllocBlock.fFrom = SLIM_FROM_ANON);
	/* set block size at tail (information for compaction) */
	/* mp_tail is tail of allocated blocks */
	mp_tail = mp + in_blocks - 1;
	mp_tail->uAllocBlock.fType = 0;
	mp_tail->uAllocBlock.fSize = (slim_short)in_blocks;
	/* mp is valid after mp_tail is updated */
	SLIM_TANK_VERIFY_MEMBLOCK(self, mp);
	self->fRemainingBlocks -= in_blocks;
	if (back_size > 0){
		/* chain as free block */
		i = in_block + in_blocks;
		mp = &self->fHeapMap[i];
		mp->uFree.fType = -1;
		mp->uFree.fSize = (slim_short)back_size;
		mp->uFree.fNext = next_free;
		mp->uFree.fPrev = prev_free;
		self->fHeapMap[prev_free].uFree.fNext = i;
		self->fHeapMap[next_free].uFree.fPrev = i;
		SLIM_TANK_VERIFY_ASSERT_BLOCKNUMBER(self, i);
		SLIM_TANK_VERIFY_MEMBLOCK(self, mp);
	}
}

static void *
TTank_realloc_block(TTank *self, TTank *main_tank, void *in_addr, slim_int in_bytes, slim_int in_flag, slim_int block, slim_int *out_block)
{
	slim_int type, want_blocks, bytes_save;
	TMemBlock *mp;
	void *p;
	TMemFragSpec *mspec;
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
	slim_int consumption_memory_old_size, consumption_memory_new_size;
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

	SLIM_ENTER(TTank_realloc_block);

	/* do not compact, because realloc_block use free and restore, which does not handle compaction */
	in_flag |= SLIM_MEMORY_DONOT_COMPACTION;

	/* special case */
	if (in_bytes < 0) {
		return slim_nil;
	} else if (in_addr == slim_nil) {
		return TTank_alloc_block(self, main_tank, in_bytes, in_flag, out_block);
	}
	
	mp = &self->fHeapMap[block];
	type = mp->uAllocBlock.fType;
	SLIM_TANK_VERIFY_MEMBLOCK(self, mp);

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
	slim_consumption_memory_realloc_block();
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

	if (type == 0){
		/* normal block */
		
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
		consumption_memory_old_size = mp->uAllocBlock.fSize << SLIM_MEMORY_BLOG;
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

		if (in_bytes + SLIM_MEMORY_FRAGSPEC_SIZE <= SLIM_MEMORY_BSIZE / 2){
			if (mp->uAllocBlock.fLockCount > 0){
				SLIM_ASSERT(mp->uAllocBlock.fLockCount == 0);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
				slim_consumption_memory_realloc(-1, consumption_memory_old_size);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */
				return slim_nil;
			}
			/* reallocate to a fragment */
			p = TTank_alloc_block(self, main_tank, in_bytes, in_flag, out_block);
			if (p){
				TTank_LOCK_BLOCK_PROTECT_DEBUG(self, p, 1);
				TTank_LOCK_BLOCK_PROTECT_DEBUG(self, in_addr, 1);
				slim_memcpy(p, in_addr, in_bytes);
				TTank_LOCK_BLOCK_PROTECT_DEBUG(self, p, -1);
				TTank_LOCK_BLOCK_PROTECT_DEBUG(self, in_addr, -1);
				TTank_free_block(self, in_addr, SLIM_TANK_PURGE_REALLOC_BLOCK_FRAGMENT, block);

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
				consumption_memory_new_size = (1 << ((&self->fHeapMap[*out_block])->uAllocBlock.fType)); /* OK */
				slim_consumption_memory_realloc(consumption_memory_new_size, consumption_memory_old_size);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

				return p;
			}else{
				*out_block = block;
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
				/* consumption_memory_new_size = consumption_memory_old_size; */
				consumption_memory_new_size = (1 << ((&self->fHeapMap[*out_block])->uAllocBlock.fType));
				slim_consumption_memory_realloc(consumption_memory_new_size, consumption_memory_old_size);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */
				return in_addr;
			}
		}
		/* reallocate to a normal block */
		want_blocks = SLIM_HOWMANY(in_bytes, SLIM_MEMORY_BSIZE);
		if (want_blocks < mp->uAllocBlock.fSize){
			TMemBlock *mp_tail;
			/* reallocate to a smaller block */
			/* divide the block into two allocated blocks and free the latter */
			slim_int latter_blocks = mp->uAllocBlock.fSize - want_blocks;
			if (mp->uAllocBlock.fLockCount > 0) {
				SLIM_ASSERT(mp->uAllocBlock.fLockCount == 0);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
				slim_consumption_memory_realloc(-1, consumption_memory_old_size);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */
				return slim_nil;
			} 
			/* make smaller former blocks */
			mp->uAllocBlock.fType = 0;
			mp->uAllocBlock.fSize = (slim_short)want_blocks;
			/* set block size at tail (information for compaction) */
			/* mp_tail is tail of allocated blocks */
			mp_tail = mp + want_blocks - 1;
			mp_tail->uAllocBlock.fType = 0;
			mp_tail->uAllocBlock.fSize = (slim_short)want_blocks;
			/* mp is valid after mp_tail is updated */
			SLIM_TANK_VERIFY_MEMBLOCK(self, mp);
			/* free latter blocks */
			mp += want_blocks;
			mp->uAllocBlock.fType = 0;
			mp->uAllocBlock.fSize = (slim_short)latter_blocks;
			mp->uAllocBlock.fLockCount = 0;
			/* set block size at tail (information for compaction) */
			/* mp_tail is tail of allocated blocks */
			mp_tail = mp + latter_blocks - 1;
			mp_tail->uAllocBlock.fType = 0;
			mp_tail->uAllocBlock.fSize = (slim_short)latter_blocks;
			/* mp is valid after mp_tail is updated */
			SLIM_TANK_VERIFY_MEMBLOCK(self, mp);
			/* free */
			TTank_free_block(self, TTank_B2A(self, block + want_blocks), SLIM_TANK_PURGE_REALLOC_BLOCK_FREE, block + want_blocks);
			*out_block = block;

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
			consumption_memory_new_size = ((&self->fHeapMap[*out_block])->uAllocBlock.fSize << SLIM_MEMORY_BLOG); /* OK */
			slim_consumption_memory_realloc(consumption_memory_new_size, consumption_memory_old_size);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

			return in_addr;
		}else if (want_blocks > mp->uAllocBlock.fSize){
			/* reallocate to a larger block */
			if (mp->uAllocBlock.fLockCount > 0){
				SLIM_ASSERT(mp->uAllocBlock.fLockCount == 0);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
				slim_consumption_memory_realloc(-1, consumption_memory_old_size); /* realloc of "Locked" is an error? */
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */
				return slim_nil;
			}
			bytes_save = mp->uAllocBlock.fSize << SLIM_MEMORY_BLOG;
			/* free and allocate */
			TTank_free_block(self, in_addr, SLIM_TANK_PURGE_NONE, block);
			p = TTank_alloc_block(self, main_tank, in_bytes, in_flag, out_block);
			if (p == slim_nil){
				TTank_restore_block(self, block, bytes_save >> SLIM_MEMORY_BLOG);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
				slim_consumption_memory_realloc(-1, consumption_memory_old_size);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */
				return slim_nil;
			}
			if (p != in_addr) {
				TTank_LOCK_BLOCK_PROTECT_DEBUG(self, p, 1);
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
				slim_tank_memory_protect_block(in_addr, bytes_save, slim_true);
#endif /* defined(SLIM_CONFIG_MEMORY_PROTECT_DEBUG) */
				slim_memmove(p, in_addr, bytes_save);
				TTank_LOCK_BLOCK_PROTECT_DEBUG(self, p, -1);
			}

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
			consumption_memory_new_size = ((&self->fHeapMap[*out_block])->uAllocBlock.fSize << SLIM_MEMORY_BLOG); /* OK */
			slim_consumption_memory_realloc(consumption_memory_new_size, consumption_memory_old_size);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

			return p;
		}else{
			/* as is */
			*out_block = block;
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
			/* consumption_memory_new_size = consumption_memory_old_size; */
			consumption_memory_new_size = ((&self->fHeapMap[*out_block])->uAllocBlock.fSize << SLIM_MEMORY_BLOG); /* OK */
			slim_consumption_memory_realloc(consumption_memory_new_size, consumption_memory_old_size);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */
			return in_addr;
		}
	}else{
		/* fragment */

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
		consumption_memory_old_size = 1 << type;
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

		if ((1 << (type - 1)) < in_bytes + SLIM_MEMORY_FRAGSPEC_SIZE &&
								in_bytes + SLIM_MEMORY_FRAGSPEC_SIZE <= (1 << type)){
			/* new fragment is the same size. let it be */
			*out_block = block;
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
			/* consumption_memory_new_size = consumption_memory_old_size; */
			consumption_memory_new_size = (1 << ((&self->fHeapMap[*out_block])->uAllocBlock.fType)); /* OK */
			slim_consumption_memory_realloc(consumption_memory_new_size, consumption_memory_old_size);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */
			return in_addr;
		}else{
			/* new fragment has a different size. free and alloc */
			mspec = (TMemFragSpec *)((slim_byte *)in_addr - SLIM_MEMORY_FRAGSPEC_SIZE);
			if (mspec->fLockCount > 0){
				SLIM_ASSERT(mspec->fLockCount == 0);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
				slim_consumption_memory_realloc(-1, consumption_memory_old_size); /* realloc of "Locked" is an error? */
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */				
				return slim_nil;
			}
			p = TTank_alloc_block(self, main_tank, in_bytes, in_flag, out_block);
			if (p){
				bytes_save = (1 << type) - SLIM_MEMORY_FRAGSPEC_SIZE;
				if (in_bytes > bytes_save) {
					in_bytes = bytes_save;
				}
				TTank_LOCK_BLOCK_PROTECT_DEBUG(self, p, 1);
				TTank_LOCK_BLOCK_PROTECT_DEBUG(self, in_addr, 1);
				slim_memcpy(p, in_addr, in_bytes);
				TTank_LOCK_BLOCK_PROTECT_DEBUG(self, p, -1);
				TTank_LOCK_BLOCK_PROTECT_DEBUG(self, in_addr, -1);
				TTank_free_block(self, in_addr, SLIM_TANK_PURGE_REALLOC_BLOCK_NEWFRAG, block);

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
				consumption_memory_new_size = (1 << ((&self->fHeapMap[*out_block])->uAllocBlock.fType));
				if (consumption_memory_new_size == 1) { /* type == 0 */
					consumption_memory_new_size = ((&self->fHeapMap[*out_block])->uAllocBlock.fSize << SLIM_MEMORY_BLOG); /* OK */
				}
				slim_consumption_memory_realloc(consumption_memory_new_size, consumption_memory_old_size);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

				return p;
			}else{
				if ((1 << type) < in_bytes + SLIM_MEMORY_FRAGSPEC_SIZE) {
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
					slim_consumption_memory_realloc(-1, consumption_memory_old_size);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */
					return slim_nil;
				} else {
					*out_block = block;
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
					/* consumption_memory_new_size = consumption_memory_old_size; */
					consumption_memory_new_size = (1 << ((&self->fHeapMap[*out_block])->uAllocBlock.fType));
					slim_consumption_memory_realloc(consumption_memory_new_size, consumption_memory_old_size);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */
					return in_addr;
				}
			}
		}
	}
}

static slim_int
TTank_block_size(TTank *self, void *in_addr, slim_int block)
{
	slim_int type;
	TMemBlock *mp;

	SLIM_ENTER(TTank_block_size);

	/* determine block and type */
	mp = &self->fHeapMap[block];
	type = mp->uAllocBlock.fType;

	/* calculate block size */
	if (type == 0) {
		return mp->uAllocBlock.fSize << SLIM_MEMORY_BLOG;
	} else {
		return (1 << type) - SLIM_MEMORY_FRAGSPEC_SIZE;
	}
}

#ifdef SLIM_CONFIG_MEMORY_DEBUG
static slim_int
slim_tank_memory_block_size(void *in_addr)
{
	TTank *tank = Tank_MemoryToTank(in_addr);
	if (!tank) {
		return 0;
	}
	return TTank_block_size(tank, in_addr, TTank_A2B(tank, in_addr));
}
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */

#ifdef SLIM_CONFIG_INLINE_slim_tank_handle_unlock_x
void
#else
static void
#endif
TTank_lock_block(TTank *self, void *in_addr, slim_int in_incr, slim_int block)
{
	slim_int type;
	TMemBlock *mp;
	TMemFragSpec *mspec;

	SLIM_ENTER(TTank_lock_block);

	mp = &self->fHeapMap[block];
	type = mp->uAllocBlock.fType;

	/* increment lock count */
	SLIM_ASSERT(type >= 0);		/* Don't lock free block */
	if (type == 0){
		mp->uAllocBlock.fLockCount += in_incr;
		SLIM_ASSERT(mp->uAllocBlock.fLockCount >= 0);
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
		if (in_incr > 0 && mp->uAllocBlock.fLockCount == in_incr) {
			slim_tank_memory_protect_block(SLIM_ROUNDDOWN_A_P2(in_addr, SLIM_MEMORY_BSIZE), mp->uAllocBlock.fSize * SLIM_MEMORY_BSIZE, slim_true);
		} else if (mp->uAllocBlock.fLockCount == 0) {
			slim_tank_memory_protect_block(SLIM_ROUNDDOWN_A_P2(in_addr, SLIM_MEMORY_BSIZE), mp->uAllocBlock.fSize * SLIM_MEMORY_BSIZE, slim_false);
		}
#endif /* defined(SLIM_CONFIG_MEMORY_PROTECT_DEBUG) */
	}else{
		mspec = (TMemFragSpec *)((slim_byte *)in_addr - SLIM_MEMORY_FRAGSPEC_SIZE);
		SLIM_TANK_ON_MEMORY_DEBUG(SLIM_ASSERT(mspec->fFrom != SLIM_MEMORY_FROM_FREED)); /* Freed fragment */
		mspec->fLockCount += in_incr;
		SLIM_ASSERT(mspec->fLockCount >= 0);
	}
}

static void
TTank_block_set_mptr(TTank *self, void *in_addr, void **in_mptr, slim_int block)
{
	slim_int type;
	TMemBlock *mp;

	SLIM_ENTER(TTank_block_set_mptr);

	/* determine block and type */
	mp = &self->fHeapMap[block];
	type = mp->uAllocBlock.fType;

	/* set master pointer reverse link */
	if (type == 0) {
		mp->uAllocBlock.fMasterPtr = in_mptr;
	}

	/* next pointer of in_mptr is TTank * */
	*(TTank **)(in_mptr + 1) = self; /* hs */

	SLIM_TANK_VERIFY_MEMBLOCK(self, mp);
}

#ifdef SLIM_CONFIG_MEMORY_DEBUG
slim_word
TTank_block_from(TTank *self, void *in_addr)
{
	slim_int block, type;
	TMemBlock *mp;

	SLIM_ENTER(TTank_block_from);

	/* determine block and type */
	block = TTank_A2B(self, in_addr);
	mp = &self->fHeapMap[block];
	type = mp->uAllocBlock.fType;
	SLIM_TANK_VERIFY_MEMBLOCK(self, mp);

	/* calculate block size */
	if (type == 0) {
		return mp->uAllocBlock.fFrom;
	} else {
		return ((TMemFragSpec *)((slim_byte *)in_addr - SLIM_MEMORY_FRAGSPEC_SIZE))->fFrom;
	}
}
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */

#ifdef SLIM_CONFIG_MEMORY_DEBUG
slim_word
slim_tank_memory_block_from(void *in_addr)
{
	TTank *tank;

	SLIM_ENTER(slim_tank_memory_block_from);

	tank = Tank_MemoryToTank(in_addr);
	return TTank_block_from(tank, in_addr);
}
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */

#ifdef SLIM_CONFIG_MEMORY_DEBUG
void
TTank_block_set_from(TTank *self, void *in_addr, slim_word in_from)
{
	slim_int block, type;
	TMemBlock *mp;

	SLIM_ENTER(TTank_block_set_from);

	/* determine block and type */
	block = TTank_A2B(self, in_addr);
	mp = &self->fHeapMap[block];
	type = mp->uAllocBlock.fType;
	SLIM_TANK_VERIFY_MEMBLOCK(self, mp);

	/* calculate block size */
	if (type == 0) {
		mp->uAllocBlock.fFrom = in_from;
	} else {
		((TMemFragSpec *)((slim_byte *)in_addr - SLIM_MEMORY_FRAGSPEC_SIZE))->fFrom = in_from;
	}
}
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */

#ifdef SLIM_CONFIG_MEMORY_DEBUG
void
slim_tank_memory_block_set_from(void *in_addr, slim_word in_from)
{
	TTank *tank;
	
	SLIM_ENTER(slim_tank_memory_block_set_from);

	tank = Tank_MemoryToTank(in_addr);
	TTank_block_set_from(tank, in_addr, in_from);
}
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */

static TMasterPtrBlk *
Tank_alloc_mptrblk(TTank *main_tank, slim_int *out_block)
{
	TMasterPtrBlk *mptrblk;

	SLIM_ENTER(Tank_alloc_mptrblk);

#ifdef SLIM_TANK_DECOMPACT_DEBUG
	gDebug_AllocMptrblkCounter++;
	if (gDebug_AllocMptrblkCounter > SLIM_MEMORY_DEF_MPTRBLKS && gDebug_AllocMptrblkCounter % 3 == 0) {
		return slim_nil;
	}
#endif /* defined(SLIM_TANK_DECOMPACT_DEBUG) */

	mptrblk = TTank_alloc_block(main_tank, main_tank, SLIM_MEMORY_BSIZE, SLIM_MEMORY_HIGH, out_block);
	if (mptrblk == slim_nil){
		return slim_nil;
	}
	TTank_BLOCK_SET_FROM(main_tank, mptrblk, SLIM_MEMORY_FROM_MPTR);
	TTank_lock_block(main_tank, mptrblk, 1, *out_block);
	slim_memset(mptrblk, 0, SLIM_MEMORY_BSIZE);
	mptrblk->fFree = (slim_short)SLIM_MEMORY_MPTRS_PER_BLK;

	SLIM_MEMORY_DEBUGNOTIFY(ALLOCMPTRBLK, mptrblk, mptrblk, SLIM_MEMORY_BSIZE, SLIM_MEMORY_BSIZE, SLIM_MEMORY_FROM_MPTR, main_tank, slim_nil);

	return mptrblk;
}

static void
TTank_init_mptr(TTank *self, slim_bool in_main_tank)
{
	TMasterPtrBlk *mptrblk;
	TMasterPtrBlk *mptrblk_prev;
	slim_int i;
	slim_int block;

	SLIM_ENTER(TTank_init_mptr);

	if (in_main_tank) {
		SLIM_TANK_VERIFY_ASSERT(self == Tank_MainTank());
		mptrblk = Tank_alloc_mptrblk(self, &block);
		SLIM_ASSERT(mptrblk);
		self->fMPtrBlk = mptrblk;
		mptrblk_prev = mptrblk;
		for (i = 1; i < SLIM_MEMORY_DEF_MPTRBLKS; i++){
			mptrblk = Tank_alloc_mptrblk(self, &block);
			mptrblk_prev->fNext = (slim_short)block;
			mptrblk_prev = mptrblk;
		}
		mptrblk->fNext = -1;
		self->fPersistMPtrBound = block;
		self->fCurMPtrBlk = self->fMPtrBlk;
		self->fMPtrIndex = 0;
	} else {
		SLIM_TANK_VERIFY_ASSERT(self != Tank_MainTank());
		self->fMPtrBlk = slim_nil;
		self->fPersistMPtrBound = 0;
		self->fCurMPtrBlk = slim_nil;
		self->fMPtrIndex = 0;
	}
}

/* Just for verification */
#ifdef SLIM_CONFIG_MEMORY_DEBUG
static void
TTank_fini_mptr(TTank *self, slim_bool in_main_tank)
{
	if (in_main_tank) {
		/* check master pointer block */
		TMasterPtrBlk *mptrblk = self->fMPtrBlk;
		SLIM_TANK_VERIFY_ASSERT(self == Tank_MainTank());
		while (mptrblk->fNext > 0) {
			SLIM_ASSERT(mptrblk->fFree == SLIM_MEMORY_MPTRS_PER_BLK);
			mptrblk = TTank_B2A(self, mptrblk->fNext);
		}
	} else {
		SLIM_TANK_VERIFY_ASSERT(self != Tank_MainTank());
		SLIM_TANK_VERIFY_ASSERT(self->fMPtrBlk == slim_nil);
		SLIM_TANK_VERIFY_ASSERT(self->fPersistMPtrBound == 0);
		SLIM_TANK_VERIFY_ASSERT(self->fCurMPtrBlk == slim_nil);
		SLIM_TANK_VERIFY_ASSERT(self->fMPtrIndex == 0);
	}
}
#else /* !defined(SLIM_CONFIG_MEMORY_DEBUG) */
#define TTank_fini_mptr(tank, flag) ((void)0)
#endif /* !defined(SLIM_CONFIG_MEMORY_DEBUG) */

static void **
Tank_alloc_mptr_entry(TTank *main_tank, slim_int *out_block)
{
	TMasterPtrBlk *mptrblk;
	TMasterPtrBlk *insert;
	slim_int i;
	void **p;

	SLIM_ENTER(Tank_alloc_mptr_entry);

again:
	mptrblk = main_tank->fCurMPtrBlk;
	for (;;){
		if (mptrblk->fFree > 0){
			for (i = main_tank->fMPtrIndex, p = &mptrblk->fMasterPtrAndTank[i]; i < SLIM_MEMORY_MPTRS_PER_BLK; i += 2, p += 2) {
				if (*p == slim_nil) {
					goto found;
				}
			}
			for (i = 0, p = &mptrblk->fMasterPtrAndTank[i]; i < main_tank->fMPtrIndex; i += 2, p += 2) {
				if (*p == slim_nil) {
					goto found;
				}
			}
			/* never reaches here */
			SLIM_ASSERT(slim_false);
found:
			SLIM_TANK_VERIFY_ASSERT(p[0] == slim_nil);
			SLIM_TANK_VERIFY_ASSERT(p[1] == slim_nil);
			mptrblk->fFree -= 2; /* hs */
			main_tank->fCurMPtrBlk = mptrblk;
			main_tank->fMPtrIndex = i + 2; /* hs */
			*out_block = TTank_A2B(main_tank, mptrblk);
			p[1] = main_tank; /* hs */
			return p;
		}
		if (mptrblk->fNext < 0) {
			break;
		}
		mptrblk = TTank_B2A(main_tank, mptrblk->fNext);
	}
	mptrblk = Tank_alloc_mptrblk(main_tank, &i);
	if (mptrblk == slim_nil) {
		return slim_nil;
	}
	*out_block = i;
	/* insert new mptrblk, heigher block first */
	insert = main_tank->fMPtrBlk;
	SLIM_TANK_VERIFY_ASSERT(insert);
	while (insert->fNext > i) {
		insert = TTank_B2A(main_tank, insert->fNext);
	}
	mptrblk->fNext = insert->fNext;
	insert->fNext = (slim_short)i;
	main_tank->fCurMPtrBlk = mptrblk;
	main_tank->fMPtrIndex = 0;
	goto again;
}

static void
Tank_free_mptr_entry(TTank *main_tank, void **in_mptr, slim_int block)
{
	TMasterPtrBlk *mptrblk;
	TMasterPtrBlk *prev;

	SLIM_ENTER(Tank_free_mptr_entry);

	mptrblk = SLIM_MEMORY_MPTRBLK(in_mptr);
	in_mptr[0] = slim_nil;
	in_mptr[1] = slim_nil;
	mptrblk->fFree += 2;
	if (mptrblk->fFree != SLIM_MEMORY_MPTRS_PER_BLK || block >= main_tank->fPersistMPtrBound)
	{
		/* reuse higher master pointer block */
		if (main_tank->fCurMPtrBlk < mptrblk) {
			main_tank->fCurMPtrBlk = mptrblk;
			main_tank->fMPtrIndex = in_mptr - &mptrblk->fMasterPtrAndTank[0];
			SLIM_TANK_VERIFY_ASSERT(main_tank->fMPtrIndex % 2 == 0);
		}
	}else{
		prev = main_tank->fMPtrBlk;
		SLIM_TANK_VERIFY_ASSERT(prev);
		while (prev->fNext != block) {
			prev = TTank_B2A(main_tank, prev->fNext);
		}
		prev->fNext = mptrblk->fNext;
		TTank_lock_block(main_tank, mptrblk, -1, block);
		/* Tank_free_mptrblk */
		TTank_free_block(main_tank, mptrblk, SLIM_TANK_PURGE_FREE_MPTR, block);
		main_tank->fCurMPtrBlk = main_tank->fMPtrBlk;
		main_tank->fMPtrIndex = 0;

		SLIM_MEMORY_DEBUGNOTIFY(FREEMPTRBLK, mptrblk, mptrblk, 0, 0, 0, main_tank, slim_nil);
	}
}

static slim_bool
slim_tank_memory_invoke_new_handler(slim_int in_size)
{
	slim_int i;
	slim_bool result = slim_false;

	/* to avoid re-enter to memory manager (new handler may free memory to recover) */
	slim_tank_memory_mutex_unlock();
	for (i = 0; i < SLIM_TANK_MEMORY_MAX_NEW_HANDLERS; i++) {
		/* Ugh!: check task ID */
		if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankCallbackTable)[i].fProc) {
			if ((*SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankCallbackTable)[i].fProc)(
				SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankCallbackTable)[i].fArg,
				in_size)
			) {
				result = slim_true;
				break;
			}
		}
	}
	slim_tank_memory_mutex_lock();
	return result;
}

static slim_handle
slim_tank_handle_alloc_x(TTank *main_tank, slim_int in_size, slim_bool in_clear)
{
	void **h, *p;
	/*
	 * Tank for master pointer block and tank for blocks
	 * can be different.
	 */
	TTank *tank = main_tank;
	slim_bool extended = slim_false;
	slim_bool decompacted = slim_false;
	slim_int block, h_block;

	SLIM_ENTER(slim_tank_handle_alloc_x);

retry:
	/* Allocate a master pointer block entry in the main tank. */
	h = Tank_alloc_mptr_entry(main_tank, &h_block);
	if (h == slim_nil) {
		/* Try to decompact */
		if (!decompacted) {
			decompacted = slim_true;
			if (Tank_DeCompactForMptrEntry(main_tank)) {
				goto retry;
			}
		}

		/* Try to recover. */
		if (slim_tank_memory_invoke_new_handler(in_size)) {
			goto retry;
		}

		goto error_exit;
	}

	/* Allocate a block in the tank. */
	SLIM_TANK_VERIFY_TANK(tank);
retry2:
	p = TTank_alloc_block(tank, main_tank, in_size, SLIM_FLAG_NONE, &block);
	if (!p) {
		/* Try next tank. */
		if (!extended) {
			tank = tank->fNext;
			if (tank != main_tank) {
				SLIM_TANK_VERIFY_TANK(tank);
				goto retry2;
			}
		}

		/* Try to extend. */
		if (!extended) {
			extended = slim_true;
			tank = Tank_ExtendSubTank(in_size);
			if (tank) {
				SLIM_TANK_VERIFY_TANK(tank);
				goto retry2;
			}
		}

		/* Try to recover. */
		if (slim_tank_memory_invoke_new_handler(in_size)) {
			Tank_free_mptr_entry(main_tank, h, h_block);
			tank = main_tank;
			SLIM_TANK_VERIFY_TANK(tank);
			goto retry;
		}

		/* No way. */
		SLIM_ASSERT(extended);
		Tank_free_mptr_entry(main_tank, h, h_block);
		goto error_exit;
	}

	/* Bookkeeping */
	TTank_block_set_mptr(tank, p, h, block);
	if (in_clear) {
		TTank_LOCK_BLOCK_PROTECT_DEBUG(tank, p, 1);
		slim_memset(p, 0, in_size);
		TTank_LOCK_BLOCK_PROTECT_DEBUG(tank, p, -1);
	}
	
	TTank_BLOCK_SET_FROM(tank, p, SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom));

	*h = p;

	SLIM_TANK_VERIFY_ASSERT(tank->fHeapBase <= p);
	SLIM_TANK_VERIFY_ASSERT(p < tank->fHeapBreak);

	return (slim_handle)h;

error_exit:
	return slim_nil;

}

static slim_handle
TTank_handle_sparealloc_x(TTank *self, slim_int in_size, slim_int in_spare_blocks, slim_bool in_clear)
{
	void **h, *p;
	TTank *main_tank;
	slim_int block, h_block;

	if (self->fRemainingBlocks < in_spare_blocks) {
		return slim_nil;
	}
	main_tank = Tank_MainTank();
	h = Tank_alloc_mptr_entry(main_tank, &h_block);
	if (h == slim_nil) {
		return slim_nil;
	}
	if (self->fRemainingBlocks < in_spare_blocks){
		Tank_free_mptr_entry(main_tank, h, h_block);
		return slim_nil;
	}
	p = TTank_alloc_block(self, main_tank, in_size, SLIM_FLAG_NONE, &block);
	if (p == slim_nil){
		Tank_free_mptr_entry(main_tank, h, h_block);
		return slim_nil;
	}
	if (self->fRemainingBlocks < in_spare_blocks){
		Tank_free_mptr_entry(main_tank, h, h_block);
		TTank_free_block(self, p, SLIM_TANK_PURGE_HANDLE_SPAREALLOC_X, block);
		return slim_nil;
	}
	TTank_block_set_mptr(self, p, h, block);
	if (in_clear){
		TTank_LOCK_BLOCK_PROTECT_DEBUG(self, p, 1);
		slim_memset(p, 0, in_size);
		TTank_LOCK_BLOCK_PROTECT_DEBUG(self, p, -1);
	}
	
	TTank_BLOCK_SET_FROM(self, p, SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom));

	*h = p;
	return (slim_handle)h;
}

static slim_handle
slim_tank_handle_sparealloc_x(slim_int in_size, slim_int in_spare_blocks, slim_bool in_clear)
{
	TTank *main_tank = Tank_MainTank();
	TTank *tank = main_tank;
	
	do {
		slim_handle h;
		SLIM_TANK_VERIFY_TANK(tank);
		h = TTank_handle_sparealloc_x(tank, in_size, in_spare_blocks, in_clear);
		if (h) {
			return h;
		}
		tank = tank->fNext;
	} while (tank != main_tank);
	return slim_nil;
}

#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
static void
slim_tank_memory_check_overwrite(void *in_addr, slim_bool in_write)
{
	slim_int block;
	slim_int bytes;
	slim_int i;
	slim_int type;
	slim_byte *start_addr;
	slim_byte *end_addr;
	TTank *tank = Tank_MemoryToTank(in_addr);
	TMemBlock *mp;

	/* Setup */
	SLIM_TANK_VERIFY_TANK(tank);
	block = TTank_A2B(tank, in_addr);
	mp = &tank->fHeapMap[block];
	SLIM_TANK_VERIFY_MEMBLOCK(tank, mp);
	type = mp->uAllocBlock.fType;
	if (type > 0) {
		/* fragment */
		bytes = 1 << type;
	} else {
		/* normal blocks */
		SLIM_ASSERT(type == 0);
		bytes = mp->uAllocBlock.fSize << SLIM_MEMORY_BLOG;
	}

	/* start */
	start_addr = in_addr;
	for (i = 0; i < SLIM_MEMORY_CHECKOW_SIZE; i++) {
		#define BEGIN_CHAR  '<' /* SLIM_MEMORY_CHECKOW */
		if (in_write) {
			start_addr[i] = BEGIN_CHAR;
		} else {
			if (start_addr[i] != BEGIN_CHAR) {
				SLIM_ASSERT(start_addr[i] == BEGIN_CHAR);
			}
		}
	}

	/* end */
	end_addr = (slim_byte *)in_addr + bytes - SLIM_MEMORY_CHECKOW_BYTES;
	if (type > 0) {
		/* fragment */
		end_addr -= SLIM_MEMORY_FRAGSPEC_SIZE;
	}
	for (i = 0; i < SLIM_MEMORY_CHECKOW_SIZE; i++) {
		#define END_CHAR '>' /* SLIM_MEMORY_CHECKOW */
		if (in_write) {
			end_addr[i] = END_CHAR;
		} else {
			if (end_addr[i] != END_CHAR) {
				SLIM_ASSERT(end_addr[i] == END_CHAR);
			}
		}
	}
}
#endif /* defined(SLIM_CONFIG_MEMORY_CHECKOW_DEBUG) */

/*
 * SLIM_APIs.
 */

SLIM_API slim_bool
slim_tank_memory_initialize(void *in_start, slim_int in_len)
{
	SLIM_ENTER(slim_tank_memory_initialize);

#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
	in_start = slim_tank_memory_protect_alloc(in_len);
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryProtectBase) = in_start;
#endif /* defined(SLIM_CONFIG_MEMORY_PROTECT_DEBUG) */

	/* Initialize global vars. */
	slim_memset(&SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankCallbackTable), 0, sizeof(TCallbackTable) * SLIM_TANK_MEMORY_MAX_NEW_HANDLERS);
	slim_memset(&SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankInfo), 0, sizeof(TTankInfo));
	slim_memset(&SLIM_RESOLVE_GLOBAL_VAR(gSlim_MainTank), 0, sizeof(TTank));
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_TotalBytes) = 0;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_DetachableSubTankExist) = slim_false;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_DisableCompaction) = slim_false;

	SLIM_TANK_ON_MEMORY_DEBUG(SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryLocateCount) = 0);
	SLIM_TANK_ON_MEMORY_DEBUG(SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) = 0);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
	slim_consumption_memory_init(in_len);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

#ifdef SLIM_TANK_NOTIFY
	slim_tank_memory_debug_set_notify_proc(slim_tank_memory_debug_notify);
#endif /* defined(SLIM_TANK_NOTIFY) */

#if defined(SLIM_CONFIG_LOOM) && defined(SII_CONFIG_USE_SLIMMEMORY)
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_SIIAllocCount) = 0;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_SIIReallocCount) = 0;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_SIIFreeCount) = 0;
#endif /* end SLIM_CONFIG_LOOM && SII_CONFIG_USE_SLIMMEMORY */

	if (in_len < 0) {
		return slim_false;
	} else if (in_len == 0) {
		/*
		 * TankMemory does not allow in_len be 0.
		 * You must allocate a heap area beforehand.
		 * The area is used for the MainTank.
		 */
		return slim_false;
	} else {
		/* Create and attach the main tank. */
		Tank_CreateByArea(in_start, in_len, slim_true /* main tank */, slim_false /* not free on destroy */);
	}

	SLIM_TANK_VERIFY_ALL();

	return slim_true;
}

SLIM_API slim_bool
slim_tank_memory_set_new_handler(SLIM_MemoryNewHandlerProc in_callback, slim_opaque in_arg)
{
	slim_int i;

	SLIM_ENTER(slim_tank_memory_set_new_handler);
	/* Ugh!: multi task support !!, n entries */

	slim_tank_memory_mutex_lock();
	for (i = 0; i < SLIM_TANK_MEMORY_MAX_NEW_HANDLERS; i++) {
		if (!SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankCallbackTable)[i].fProc) {
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankCallbackTable)[i].fProc = in_callback;
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankCallbackTable)[i].fArg = in_arg;
			break;
		}
	}
	slim_tank_memory_mutex_unlock();
	SLIM_ASSERT(i < SLIM_TANK_MEMORY_MAX_NEW_HANDLERS);
	return i < SLIM_TANK_MEMORY_MAX_NEW_HANDLERS;
}

SLIM_API slim_bool
slim_tank_memory_clear_new_handler(SLIM_MemoryNewHandlerProc in_callback, slim_opaque in_arg)
{
	slim_int i;

	SLIM_ENTER(slim_tank_memory_clear_new_handler);
	/* Ugh!: multi task support !!, n entries */

	slim_tank_memory_mutex_lock();
	for (i = 0; i < SLIM_TANK_MEMORY_MAX_NEW_HANDLERS; i++) {
		if ((SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankCallbackTable)[i].fProc == in_callback) &&
			(SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankCallbackTable)[i].fArg == in_arg)) {
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankCallbackTable)[i].fProc = slim_nil;
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankCallbackTable)[i].fArg = slim_nil;
			break;
		}
	}
	slim_tank_memory_mutex_unlock();
	SLIM_ASSERT(i < SLIM_TANK_MEMORY_MAX_NEW_HANDLERS);
	return i < SLIM_TANK_MEMORY_MAX_NEW_HANDLERS;
}

SLIM_API void
slim_tank_memory_finalize(void)
{
	TTank *main_tank = Tank_MainTank();
	TTank *tank;

	SLIM_ENTER(slim_tank_memory_finalize);

	SLIM_MEMORY_CHECKLOCATE;

	SLIM_MEMORY_DEBUGNOTIFY(FINALIZE, slim_nil, slim_nil, 0, 0, 0, main_tank, slim_nil);
	/* More than SLIM_MEMORY_DEF_MPTRBLKS blocks can be allocated for memory pointer blocks. */
	SLIM_ASSERT(main_tank->fBlocks >= main_tank->fRemainingBlocks + SLIM_MEMORY_DEF_MPTRBLKS);

	/* Force destroy all subtanks. */
	tank = main_tank->fPrev;
	while (tank != main_tank) {
		/* explicitly attached tank are expected to be detached beforehand. */
		SLIM_ASSERT(tank->fFreeHeapOnDestroy);
		/* all subtanks must be detachable. */
		SLIM_ASSERT(TTank_IsDetachable(tank));
		/* destroy it. */
		Tank_Destroy(tank);
		/* tank is already broken, start again from main_tank. */ 
		tank = main_tank->fPrev;
	}

	/* Destroy the main tank. */
	Tank_Destroy(main_tank);

#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
	slim_tank_memory_protect_free(SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryProtectBase));
#endif /* defined(SLIM_CONFIG_MEMORY_PROTECT_DEBUG) */
}

/* mutex */

#ifdef SLIM_CONFIG_MULTITHREAD
SLIM_API void
slim_tank_memory_set_mutex(slim_opaque in_mutex)
{
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankMemoryMutex) = in_mutex;
}
#endif /* defined(SLIM_CONFIG_MULTITHREAD) */

/* memory */

SLIM_API void *
slim_tank_memory_alloc(slim_int in_size)
{
	void *p;
	TTank *main_tank = Tank_MainTank();
	TTank *tank = main_tank;
	slim_bool extended = slim_false;
	slim_int block;
	
	SLIM_ENTER(slim_tank_memory_alloc);
	
	slim_tank_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;

#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
#endif

retry:
	/* Allocate a block in the tank. */
	SLIM_TANK_VERIFY_TANK(tank);
	p = TTank_alloc_block(tank, main_tank, in_size, SLIM_MEMORY_HIGH, &block);
	if (p == slim_nil) {
		SLIM_MEMORY_DEBUGNOTIFY(ALLOCMEMORY, slim_nil, p, in_size, 0, 0, slim_nil, slim_nil);

		/* Try next tank. */
		if (!extended) {
			tank = tank->fNext;
			if (tank != main_tank) {
				SLIM_TANK_VERIFY_TANK(tank);
				goto retry;
			}
		}

		/* Try to extend. */
		if (!extended) {
			extended = slim_true;
			tank = Tank_ExtendSubTank(in_size);
			if (tank) {
				SLIM_TANK_VERIFY_TANK(tank);
				goto retry;
			}
		}

		/* Try to recover. */
		if (slim_tank_memory_invoke_new_handler(in_size)) {
			tank = main_tank;
			goto retry;
		}

		/* No way. */
		SLIM_ASSERT(extended);
		goto error_exit;
	}

	TTank_lock_block(tank, p, 1, block);
	SLIM_MEMORY_CHECK_OVERWRITE_WRITE(p);
	TTank_BLOCK_SET_FROM(tank, p, SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom));
	SLIM_MEMORY_DEBUGNOTIFY(ALLOCMEMORY, slim_nil, p, in_size, TTank_block_size(tank, p, block), TTank_debug_from(tank, p), slim_nil, slim_nil);

	Tank_DetachAllDetachableSubTanks(main_tank);
	slim_tank_memory_mutex_unlock();

#ifndef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	return (slim_byte *)p;
#else
	return (slim_byte *)p + SLIM_MEMORY_CHECKOW_BYTES;
#endif

error_exit:
	Tank_DetachAllDetachableSubTanks(main_tank);
	slim_tank_memory_mutex_unlock();
	return slim_nil;
}

SLIM_API void *
slim_tank_memory_zeroalloc(slim_int in_size)
{
	void *p = slim_tank_memory_alloc(in_size);

	if (p) {
		slim_memset(p, 0, in_size);
	}
	return p;
}

static void *
TTank_memory_sparealloc(TTank *self, TTank *main_tank, slim_int in_size, slim_int in_spare_blocks, slim_int *out_block)
{
	void *p;

	if (self->fRemainingBlocks < in_spare_blocks) {
		goto error_exit;
	}
#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
#endif
	p = TTank_alloc_block(self, main_tank, in_size, SLIM_MEMORY_HIGH, out_block);
	if (p == slim_nil) {
		goto error_exit;
	}
	if (self->fRemainingBlocks < in_spare_blocks){
		TTank_free_block(self, p, SLIM_TANK_PURGE_MEMORY_SPAREALLOC, *out_block);
		goto error_exit;
	}
	TTank_lock_block(self, p, 1, *out_block);
	SLIM_MEMORY_CHECK_OVERWRITE_WRITE(p);
	
	TTank_BLOCK_SET_FROM(self, p, SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom));

	SLIM_MEMORY_DEBUGNOTIFY(ALLOCMEMORY, slim_nil, p, in_size, TTank_block_size(self, p, *out_block), TTank_debug_from(self, p), slim_nil, slim_nil);

#ifndef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	return (slim_byte *)p;
#else
	return (slim_byte *)p + SLIM_MEMORY_CHECKOW_BYTES;
#endif

error_exit:
	return slim_nil;
}

/*
 * The function allocates in_size bytes and returns a pointer to the allocated memory.
 * It is guaranteed that there are at least in_spare_blocks free (not necessarily contiguous) blocks after
 * the allocation.
 * If the request fails or the spare condition does not hold, the function returns slim_nil.
 */

void *
slim_tank_memory_sparealloc(TTank *main_tank, slim_int in_size, slim_int in_spare_blocks, slim_int *out_block)
{
	TTank *tank = main_tank;
	void *p = slim_nil;

	slim_tank_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;

	do {
		SLIM_TANK_VERIFY_TANK(tank);
		p = TTank_memory_sparealloc(tank, main_tank, in_size, in_spare_blocks, out_block);
		if (p) {
			break;
		}
		tank = tank->fNext;
	} while (tank != main_tank);

	Tank_DetachAllDetachableSubTanks(main_tank);
	slim_tank_memory_mutex_unlock();
	return p;
}

SLIM_API void
slim_tank_memory_free(void *in_memory)
{
	TTank *tank;
	slim_int block;
	
	SLIM_ENTER(slim_tank_memory_free);
	
	slim_tank_memory_mutex_lock();

	tank = Tank_MemoryToTank(in_memory);
	if (!tank) {
		SLIM_DP(("Try to free invalid memory, ignored."));
		return;
	}

#ifndef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	in_memory = (slim_byte *)in_memory;
#else
	in_memory = (slim_byte *)in_memory - SLIM_MEMORY_CHECKOW_BYTES;
#endif
	
	SLIM_MEMORY_CHECK_OVERWRITE_CHECK(in_memory);

	SLIM_MEMORY_DEBUGNOTIFY(FREEMEMORY, slim_nil, in_memory, 0, 0, 0, slim_nil, slim_nil);

	block = TTank_A2B(tank, in_memory);
	TTank_lock_block(tank, in_memory, -1, block);
	TTank_free_block(tank, in_memory, SLIM_TANK_PURGE_MEMORY_FREE, block);
	slim_tank_memory_mutex_unlock();
}

SLIM_API void *
slim_tank_memory_realloc(void *in_memory, slim_int in_size)
{
	void *p;
	TTank *tank;
	TTank *org_tank;
	TTank *main_tank = Tank_MainTank();
	slim_int org_size;
	slim_bool is_compact = slim_false;
	slim_int org_block, new_block;
	SLIM_TANK_ON_MEMORY_DEBUG(slim_word from);
	
	SLIM_ENTER(slim_tank_memory_realloc);

	/* Outside critical section */
	if (!in_memory) {
		return slim_tank_memory_alloc(in_size);
	}

	slim_tank_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;

	org_tank = tank = Tank_MemoryToTank(in_memory);
	SLIM_ASSERT(tank);
	if (!tank) {
		/* Invalid pointer, I cannot treat this properly. */
		goto error_exit;
	}

#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
	in_memory = (slim_byte *)in_memory - SLIM_MEMORY_CHECKOW_BYTES;
	SLIM_MEMORY_CHECK_OVERWRITE_CHECK(in_memory);
#endif

	org_block = TTank_A2B(org_tank, in_memory);
	org_size = TTank_block_size(org_tank, in_memory, org_block);
	SLIM_TANK_ON_MEMORY_DEBUG(from = TTank_BLOCK_FROM(org_tank, in_memory));

retry:
	TTank_lock_block(org_tank, in_memory, -1, org_block);
	p = TTank_realloc_block(org_tank, main_tank, in_memory, in_size, SLIM_MEMORY_HIGH, org_block, &new_block);
	if (!p) {
		TTank_lock_block(org_tank, in_memory, 1, org_block);
		SLIM_ASSERT(org_size <= in_size);
		SLIM_MEMORY_DEBUGNOTIFY(REALLOCMEMORY, in_memory, p, in_size, 0, 0, slim_nil, slim_nil);

		/* Try to compact. */
		if (!is_compact) {
			/*
			 * Compact memory outside of TTank_realloc_block.
			 * Because TTank_realloc_block() inhibits compaction.
			 */
			is_compact = slim_true;
			Tank_CompactAllTanks(main_tank);
			goto retry;
		}

		/* Try to InterTankRealloc. */
		tank = main_tank;
		do {
			SLIM_TANK_VERIFY_TANK(tank);
			p = TTank_alloc_block(tank, main_tank, in_size, SLIM_MEMORY_HIGH, &new_block);
			if (p) {
				slim_memmove(p, in_memory, org_size);
				TTank_lock_block(org_tank, in_memory, -1, org_block);
				TTank_free_block(org_tank, in_memory, SLIM_TANK_PURGE_MEM_REALLOC_INTERTANK, org_block);
				goto allocated;
			}
			tank = tank->fNext;
		} while (tank != main_tank);

		/* Try to extend. */
		tank = Tank_ExtendSubTank(in_size);
		if (tank) {
			SLIM_TANK_VERIFY_TANK(tank);
			p = TTank_alloc_block(tank, main_tank, in_size, SLIM_MEMORY_HIGH, &new_block);
			SLIM_ASSERT(p);
			if (p) {
				slim_memmove(p, in_memory, org_size);
				TTank_lock_block(org_tank, in_memory, -1, org_block);
				TTank_free_block(org_tank, in_memory, SLIM_TANK_PURGE_MEM_REALLOC_EXTEND, org_block);
				goto allocated;
			}
			Tank_Destroy(tank);
			tank = slim_nil;
		}

		/* Try to recover. */
		if (slim_tank_memory_invoke_new_handler(in_size)) {
			tank = org_tank;
			goto retry;
		}

		/* No way. */
		goto error_exit;
	}

allocated:
	TTank_lock_block(tank, p, 1, new_block);
	SLIM_MEMORY_CHECK_OVERWRITE_WRITE(p);
	SLIM_MEMORY_DEBUGNOTIFY(REALLOCMEMORY, in_memory, p, in_size, TTank_block_size(tank, p, new_block), 0, org_tank, tank);
	TTank_BLOCK_SET_FROM(tank, p, from);
	Tank_DetachAllDetachableSubTanks(main_tank);
	slim_tank_memory_mutex_unlock();
#ifndef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	return (slim_byte *)p;
#else
	return (slim_byte *)p + SLIM_MEMORY_CHECKOW_BYTES;
#endif

error_exit:
	Tank_DetachAllDetachableSubTanks(main_tank);
	slim_tank_memory_mutex_unlock();
	return slim_nil;
}

SLIM_API slim_handle
slim_tank_handle_alloc(slim_int in_size)
{
	slim_handle h;
	TTank *main_tank = Tank_MainTank();

	slim_tank_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;
	SLIM_TANK_VERIFY_ALL();

#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
#endif
	h = slim_tank_handle_alloc_x(main_tank, in_size, slim_false);
	if (h) {
		SLIM_MEMORY_CHECK_OVERWRITE_WRITE(*(void**)h);
	}

	SLIM_MEMORY_DEBUGNOTIFY_HANDLE(ALLOCHANDLE, h, in_size, slim_nil, slim_nil);
	SLIM_TANK_VERIFY_ALL();
	Tank_DetachAllDetachableSubTanks(main_tank);
	slim_tank_memory_mutex_unlock();
	return h;
}

SLIM_API slim_handle
slim_tank_handle_zeroalloc(slim_int in_size)
{
	slim_handle h;
	TTank *main_tank = Tank_MainTank();

	slim_tank_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;
	SLIM_TANK_VERIFY_ALL();

#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
#endif
	h = slim_tank_handle_alloc_x(main_tank, in_size, slim_true);
	if (h) {
		SLIM_MEMORY_CHECK_OVERWRITE_WRITE(*(void**)h);
	}

	SLIM_MEMORY_DEBUGNOTIFY_HANDLE(ALLOCHANDLE, h, in_size, slim_nil, slim_nil);
	SLIM_TANK_VERIFY_ALL();
	Tank_DetachAllDetachableSubTanks(main_tank);
	slim_tank_memory_mutex_unlock();
	return h;
}

SLIM_API slim_handle
slim_tank_handle_calloc(slim_int in_elements, slim_int in_element_size)
{
	slim_handle h;
	TTank *main_tank = Tank_MainTank();
	slim_int size;

	slim_tank_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;
	SLIM_TANK_VERIFY_ALL();

#ifndef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	size = in_elements * in_element_size;
#else
	size = in_elements * in_element_size + SLIM_MEMORY_CHECKOW_BYTES * 2;
#endif
	h = slim_tank_handle_alloc_x(main_tank, size, slim_true);
	if (h) {
		SLIM_MEMORY_CHECK_OVERWRITE_WRITE(*(void**)h);
	}

	SLIM_MEMORY_DEBUGNOTIFY_HANDLE(ALLOCHANDLE, h, size, slim_nil, slim_nil);
	SLIM_TANK_VERIFY_ALL();
	Tank_DetachAllDetachableSubTanks(main_tank);
	slim_tank_memory_mutex_unlock();
	return h;
}

/*
 * The function allocates in_size bytes and returns a handle to the allocated memory.
 * It is guaranteed that there are at least in_spare_blocks free (not necessarily contiguous) blocks after
 * the allocation.
 * If the request fails or the spare condition does not hold, the function returns slim_nil.
 */

slim_handle
slim_tank_handle_sparealloc(slim_int in_size, slim_int in_spare_blocks)
{
	slim_handle h;

	slim_tank_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;
	SLIM_TANK_VERIFY_ALL();

#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
#endif
	h = slim_tank_handle_sparealloc_x(in_size, in_spare_blocks, slim_false);
	if (h) {
		SLIM_MEMORY_CHECK_OVERWRITE_WRITE(*(void**)h);
	}

	SLIM_MEMORY_DEBUGNOTIFY_HANDLE(ALLOCHANDLE, h, in_size, slim_nil, slim_nil);
	SLIM_TANK_VERIFY_ALL();
	Tank_DetachAllDetachableSubTanks(Tank_MainTank());
	slim_tank_memory_mutex_unlock();
	return h;
}

SLIM_API void
slim_tank_handle_free(slim_handle in_handle)
{
	void **h;
	TTank *tank;
	void *p;
	TTank *main_tank = Tank_MainTank();

	SLIM_ENTER(slim_tank_handle_free);
	SLIM_ASSERT(in_handle);
	slim_tank_memory_mutex_lock();
	SLIM_TANK_VERIFY_ALL();
	SLIM_TANK_VERIFY_HANDLE(in_handle);

	h = (void **)in_handle;
	p = *h;
	tank = Tank_HandleToTank(in_handle);
	SLIM_TANK_VERIFY_TANK(tank);
	SLIM_MEMORY_CHECK_OVERWRITE_CHECK(p);
	SLIM_MEMORY_DEBUGNOTIFY(FREEHANDLE, h, p, 0, 0, 0, tank, slim_nil);

	TTank_free_block(tank, p, SLIM_TANK_PURGE_HANDLE_FREE, TTank_A2B(tank, p));
	Tank_free_mptr_entry(main_tank, h, TTank_A2B(main_tank, h));

	SLIM_TANK_VERIFY_ALL();
	slim_tank_memory_mutex_unlock();
}

SLIM_API slim_int
slim_tank_handle_size(slim_handle in_handle)
{
	void **h;
	TTank *tank;
	void *p;
	slim_int size;

	SLIM_ENTER(slim_tank_handle_size);
	SLIM_ASSERT(in_handle);
	slim_tank_memory_mutex_lock();
	SLIM_TANK_VERIFY_ALL();

	h = (void **)in_handle;
 	tank = Tank_HandleToTank(in_handle);
	SLIM_TANK_VERIFY_TANK(tank);
	p = *h;
	size = TTank_block_size(tank, p, TTank_A2B(tank, p));
#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG 
	size -= SLIM_MEMORY_CHECKOW_BYTES * 2;
#endif

	SLIM_TANK_VERIFY_ALL();
	slim_tank_memory_mutex_unlock();
	return size;
}

SLIM_API void *
slim_tank_handle_lock(slim_handle in_handle)
{
	void **h, *p;
	TTank *tank;
	
	SLIM_ENTER(slim_tank_handle_lock);
#ifdef STB_PATCHES_TANK_REPORT_ZEROPTR_LOCKING_4JIRA_NDSNF69
	if (in_handle == slim_nil) {
		SLIM_DP(("BUG! TRYING A ZERO HANDLE LOCK!"));
		return slim_nil;
	}
#endif /* STB_PATCHES_TANK_REPORT_ZEROPTR_LOCKING_4JIRA_NDSNF69 */
	slim_tank_memory_mutex_lock();

	h = (void **)in_handle;
	SLIM_MEMORY_CHECK_OVERWRITE_CHECK(*h);

	tank = Tank_HandleToTank(in_handle);
	SLIM_TANK_VERIFY_TANK(tank);
	p = (slim_byte *)*h;
	TTank_lock_block(tank, p, 1, TTank_A2B(tank, p));
#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	p = ((slim_byte*)p) + SLIM_MEMORY_CHECKOW_BYTES;
#endif

	SLIM_MEMORY_DEBUGNOTIFY(LOCKHANDLE, h, *h, 1, 0, 0, tank, slim_nil);

	slim_tank_memory_mutex_unlock();
	return p;
}

SLIM_API void
slim_tank_handle_unlock(slim_handle in_handle)
{
	void **h;
	TTank *tank;
	void *p;
	
	SLIM_ENTER(slim_tank_handle_unlock);
#ifdef STB_PATCHES_TANK_REPORT_ZEROPTR_LOCKING_4JIRA_NDSNF69
	if (in_handle == slim_nil) {
		SLIM_DP(("BUG! TRYING A ZERO HANDLE UNLOCK!"));
		return;
	}
#endif /* STB_PATCHES_TANK_REPORT_ZEROPTR_LOCKING_4JIRA_NDSNF69 */
	slim_tank_memory_mutex_lock();

	h = (void **)in_handle;
	SLIM_MEMORY_CHECK_OVERWRITE_CHECK(*h);

	tank = Tank_HandleToTank(in_handle);
	SLIM_TANK_VERIFY_TANK(tank);
	p = *h;
	TTank_lock_block(tank, p, -1, TTank_A2B(tank, p));

	SLIM_MEMORY_DEBUGNOTIFY(LOCKHANDLE, h, *h, -1, 0, 0, tank, slim_nil);

	slim_tank_memory_mutex_unlock();
}

#ifdef SLIM_CONFIG_MEMORY_DEBUG
SLIM_API void *
slim_tank_handle_locate_d(slim_handle in_handle)
{
	void **h;
	TTank *tank;
	TMemFragSpec *mspec;
	slim_int block;
	TMemBlock *mp;

	h = (void **)in_handle;
	SLIM_MEMORY_CHECK_OVERWRITE_CHECK(*h);
	tank = Tank_HandleToTank(in_handle);
	SLIM_TANK_VERIFY_TANK(tank);
	block = TTank_A2B(tank, *h);
	mp = &tank->fHeapMap[block];
	SLIM_TANK_VERIFY_MEMBLOCK(tank, mp);
	SLIM_ASSERT(mp->uAllocBlock.fType >= 0); /* Don't locate free block */
	if (mp->uAllocBlock.fType > 0) { /* Fragment */
		mspec = (TMemFragSpec *)(((slim_byte *)*h) - SLIM_MEMORY_FRAGSPEC_SIZE);
		SLIM_ASSERT(mspec->fFrom != SLIM_MEMORY_FROM_FREED);
	}

	SLIM_MEMORY_DEBUGNOTIFY(LOCATEHANDLE, in_handle, *h, 1, 0, 0, slim_nil, slim_nil);

	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryLocateCount)++;

#ifndef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	return (slim_byte *)*h;
#else
	return (slim_byte *)*h + SLIM_MEMORY_CHECKOW_BYTES;
#endif
}
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */

#ifdef SLIM_CONFIG_MEMORY_DEBUG
SLIM_API void
slim_tank_handle_unlocate_d(slim_handle in_handle)
{
	void **h;
	TTank *tank;

	h = (void **)in_handle;
	SLIM_MEMORY_CHECK_OVERWRITE_CHECK(*h);

	SLIM_MEMORY_DEBUGNOTIFY(LOCATEHANDLE, in_handle, *h, -1, 0, 0, slim_nil, slim_nil);

	tank = Tank_HandleToTank(in_handle);
	SLIM_TANK_VERIFY_TANK(tank);

	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryLocateCount)--;

	SLIM_ASSERT(SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryLocateCount) >= 0);
}
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */

#ifdef SLIM_CONFIG_MEMORY_DEBUG
SLIM_API void *
slim_tank_vhandle_locate_d(slim_vhandle in_vhandle)
{
	void **h;
	TTank *tank;
	TMemFragSpec *mspec;
	slim_int block;
	TMemBlock *mp;

	h = (void **)in_vhandle;
	SLIM_MEMORY_CHECK_OVERWRITE_CHECK(*h);
	tank = Tank_HandleToTank(in_vhandle);
	SLIM_TANK_VERIFY_TANK(tank);
	block = TTank_A2B(tank, *h);
	mp = &tank->fHeapMap[block];
	SLIM_TANK_VERIFY_MEMBLOCK(tank, mp);
	SLIM_ASSERT(mp->uAllocBlock.fType >= 0); /* Don't locate free block */
	if (mp->uAllocBlock.fType > 0) { /* Fragment */
		mspec = (TMemFragSpec *)(((slim_byte *)*h) - SLIM_MEMORY_FRAGSPEC_SIZE);
		SLIM_ASSERT(mspec->fFrom != SLIM_MEMORY_FROM_FREED);
	}

	SLIM_MEMORY_DEBUGNOTIFY(LOCATEVHANDLE, in_vhandle, *h, 1, 0, 0, tank, tank);

	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryLocateCount)++;

#ifndef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	return (slim_byte *)*h;
#else
	return (slim_byte *)*h + SLIM_MEMORY_CHECKOW_BYTES;
#endif
}
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */

#ifdef SLIM_CONFIG_MEMORY_DEBUG
SLIM_API void
slim_tank_vhandle_unlocate_d(slim_vhandle in_vhandle)
{
	void **h;
	TTank *tank;

	h = (void **)in_vhandle;
	SLIM_MEMORY_CHECK_OVERWRITE_CHECK(*h);

	SLIM_MEMORY_DEBUGNOTIFY(LOCATEVHANDLE, in_vhandle, *h, -1, 0, 0, slim_nil, slim_nil);

	tank = Tank_HandleToTank(in_vhandle);
	SLIM_TANK_VERIFY_TANK(tank);

	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryLocateCount)--;

	SLIM_ASSERT(SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryLocateCount) >= 0);
}
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */

SLIM_API slim_vhandle
slim_tank_vhandle_alloc(slim_int in_size)
{
	slim_vhandle h;
	TTank *main_tank = Tank_MainTank();
	
	slim_tank_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;
	SLIM_TANK_VERIFY_ALL();

#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
#endif
	h = (slim_vhandle)slim_tank_handle_alloc_x(main_tank, in_size, slim_false);
	if (h) {
		SLIM_MEMORY_CHECK_OVERWRITE_WRITE(*(void**)h);
	}

	SLIM_MEMORY_DEBUGNOTIFY_HANDLE(ALLOCVHANDLE, h, in_size, Tank_HandleToTank(h), slim_nil);

	SLIM_TANK_VERIFY_ALL();
	Tank_DetachAllDetachableSubTanks(main_tank);
	slim_tank_memory_mutex_unlock();
	return h;
}

SLIM_API slim_vhandle
slim_tank_vhandle_zeroalloc(slim_int in_size)
{
	slim_vhandle h;
	TTank *main_tank = Tank_MainTank();

	slim_tank_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;
	SLIM_TANK_VERIFY_ALL();

#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
#endif
	h = (slim_vhandle)slim_tank_handle_alloc_x(main_tank, in_size, slim_true);
	if (h) {
		SLIM_MEMORY_CHECK_OVERWRITE_WRITE(*(void**)h);
	}

	SLIM_MEMORY_DEBUGNOTIFY_HANDLE(ALLOCVHANDLE, h, in_size, Tank_HandleToTank(h), slim_nil);

	SLIM_TANK_VERIFY_ALL();
	Tank_DetachAllDetachableSubTanks(main_tank);
	slim_tank_memory_mutex_unlock();
	return h;
}

SLIM_API slim_vhandle
slim_tank_vhandle_calloc(slim_int in_elements, slim_int in_element_size)
{
	slim_vhandle h;
	TTank *main_tank = Tank_MainTank();
	slim_int size;

	slim_tank_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;
	SLIM_TANK_VERIFY_ALL();

#ifndef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	size = in_elements * in_element_size;
#else
	size = in_elements * in_element_size + SLIM_MEMORY_CHECKOW_BYTES * 2;
#endif
	h = (slim_vhandle)slim_tank_handle_alloc_x(main_tank, size, slim_true);
	if (h) {
		SLIM_MEMORY_CHECK_OVERWRITE_WRITE(*(void**)h);
	}
	
	SLIM_MEMORY_DEBUGNOTIFY_HANDLE(ALLOCVHANDLE, h, size, Tank_HandleToTank(h), slim_nil);

	SLIM_TANK_VERIFY_ALL();
	Tank_DetachAllDetachableSubTanks(main_tank);
	slim_tank_memory_mutex_unlock();
	return h;
}

/*
 * The function allocates in_size bytes and returns a handle to the variable-size allocated memory.
 * It is guaranteed that there are at least in_spare_blocks free (not necessarily contiguous) blocks after
 * the allocation.
 * If the request fails or the spare condition does not hold, the function returns slim_nil.
 */

slim_vhandle
slim_tank_vhandle_sparealloc(slim_int in_size, slim_int in_spare_blocks)
{
	slim_vhandle h;
	
	slim_tank_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;
	SLIM_TANK_VERIFY_ALL();

#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
#endif
	h = (slim_vhandle)slim_tank_handle_sparealloc_x(in_size, in_spare_blocks, slim_false);
	if (h) {
		SLIM_MEMORY_CHECK_OVERWRITE_WRITE(*(void**)h);
	}

	SLIM_MEMORY_DEBUGNOTIFY_HANDLE(ALLOCVHANDLE, h, in_size, Tank_HandleToTank(h), slim_nil);
	SLIM_TANK_VERIFY_ALL();
	Tank_DetachAllDetachableSubTanks(Tank_MainTank());
	slim_tank_memory_mutex_unlock();
	return h;
}

SLIM_API void
slim_tank_vhandle_free(slim_vhandle in_vhandle)
{
	void **h;
	TTank *tank;
	void *p;
	TTank *main_tank = Tank_MainTank();
	
	SLIM_ENTER(slim_tank_vhandle_free);
	SLIM_ASSERT(in_vhandle);
	slim_tank_memory_mutex_lock();
	SLIM_TANK_VERIFY_ALL();
	SLIM_TANK_VERIFY_HANDLE((slim_handle)in_vhandle);

	h = (void **)in_vhandle;
	tank = Tank_HandleToTank((slim_handle)in_vhandle);
	SLIM_TANK_VERIFY_TANK(tank);

	SLIM_MEMORY_CHECK_OVERWRITE_CHECK(*h);
	SLIM_MEMORY_DEBUGNOTIFY(FREEVHANDLE, h, *h, 0, 0, 0, tank, slim_nil);

	p = *h;
	TTank_free_block(tank, p, SLIM_TANK_PURGE_VHANDLE_FREE, TTank_A2B(tank, p));
	Tank_free_mptr_entry(main_tank, h, TTank_A2B(main_tank, h));

	SLIM_TANK_VERIFY_ALL();
	slim_tank_memory_mutex_unlock();
}

SLIM_API slim_int
slim_tank_vhandle_size(slim_vhandle in_vhandle)
{
	void **h;
	TTank *tank;
	slim_int size;
	void *p;

	SLIM_ENTER(slim_tank_vhandle_size);
	SLIM_ASSERT(in_vhandle);
	slim_tank_memory_mutex_lock();
	SLIM_TANK_VERIFY_ALL();

	h = (void **)in_vhandle;
	tank = Tank_HandleToTank((slim_handle)in_vhandle);
	SLIM_TANK_VERIFY_TANK(tank);
	p = *h;
#ifndef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	size = TTank_block_size(tank, p, TTank_A2B(tank, p));
#else
	size = TTank_block_size(tank, p, TTank_A2B(tank, p)) - SLIM_MEMORY_CHECKOW_BYTES * 2;
#endif

	SLIM_TANK_VERIFY_ALL();
	slim_tank_memory_mutex_unlock();
	return size;
}

SLIM_API void *
slim_tank_vhandle_lock(slim_vhandle in_vhandle)
{
	void **h, *p;
	TTank *tank;
	
	SLIM_ENTER(slim_tank_vhandle_lock);
	slim_tank_memory_mutex_lock();

	h = (void **)in_vhandle;
	SLIM_MEMORY_CHECK_OVERWRITE_CHECK(*h);

	tank = Tank_HandleToTank((slim_handle)in_vhandle);
	SLIM_TANK_VERIFY_TANK(tank);
#ifdef STB_PATCHES_TANK_REPORT_ZEROPTR_LOCKING_4JIRA_NDSNF69
	if (tank == slim_nil) {
		SLIM_DP(("BUG! HANDLE TO TUNK IS ZERO !"));
		slim_tank_memory_mutex_unlock();
		return slim_nil;
	}
#endif /* STB_PATCHES_TANK_REPORT_ZEROPTR_LOCKING_4JIRA_NDSNF69 */
	p = *h;
	TTank_lock_block(tank, p, 1, TTank_A2B(tank, p));
#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	p = ((slim_byte *)p) + SLIM_MEMORY_CHECKOW_BYTES;
#endif

	SLIM_MEMORY_DEBUGNOTIFY(LOCKVHANDLE, h, *h, 1, 0, 0, tank, slim_nil);

	slim_tank_memory_mutex_unlock();
	return p;
}

SLIM_API void
slim_tank_vhandle_unlock(slim_vhandle in_vhandle)
{
	void **h;
	TTank *tank;
	void *p;
	
	SLIM_ENTER(slim_tank_vhandle_unlock);
	slim_tank_memory_mutex_lock();

	h = (void **)in_vhandle;
	SLIM_MEMORY_CHECK_OVERWRITE_CHECK(*h);

	tank = Tank_HandleToTank((slim_handle)in_vhandle);
	SLIM_TANK_VERIFY_TANK(tank);
	p = *h;
	TTank_lock_block(tank, p, -1, TTank_A2B(tank, p));

	SLIM_MEMORY_DEBUGNOTIFY(LOCKVHANDLE, h, *h, -1, 0, 0, tank, slim_nil);

	slim_tank_memory_mutex_unlock();
}

SLIM_API slim_bool
slim_tank_vhandle_realloc(slim_vhandle in_vhandle, slim_int in_size)
{
	void **h;
	void *p;
	TTank *tank;
	TTank *org_tank;
	TTank *main_tank = Tank_MainTank();
	slim_int org_size;
	slim_bool is_compact = slim_false;
	void *p2;
	slim_int org_block, new_block;
	SLIM_TANK_ON_MEMORY_DEBUG(slim_word from);
	
	SLIM_ENTER(slim_tank_vhandle_realloc);

	slim_tank_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;
	SLIM_TANK_VERIFY_ALL();
	SLIM_TANK_VERIFY_HANDLE((slim_handle)in_vhandle);

	h = (void **)in_vhandle;
#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
	SLIM_MEMORY_CHECK_OVERWRITE_CHECK(*h);
#endif

retry:
	org_tank = tank = Tank_HandleToTank((slim_handle)in_vhandle);
	SLIM_TANK_VERIFY_TANK(tank);
	p2 = *h;
	org_block = TTank_A2B(org_tank, p2);
	org_size = TTank_block_size(org_tank, p2, org_block);
	SLIM_TANK_ON_MEMORY_DEBUG(from = TTank_BLOCK_FROM(org_tank, p2));

	p = TTank_realloc_block(org_tank, main_tank, p2, in_size, SLIM_FLAG_NONE, org_block, &new_block);
	if (!p) {
		SLIM_ASSERT(org_size <= in_size);
		SLIM_TANK_VERIFY_ASSERT_ADDRESS(org_tank, *h);
		/* TODO: Q: necessary? */
		p2 = *h;
		TTank_block_set_mptr(org_tank, p2, h, org_block);
		TTank_BLOCK_SET_FROM(org_tank, *h, from);

		/* Worth compaction? */
		if (TTank_IsLocked(org_tank, p2, org_block))
		{
			/*
			 * If in_vhandle is not unlocked by application,
			 * do not try compaction.  
			 */
			goto error_exit;
		}

		/* Try to compact. */
		if (!is_compact) {
			/*
			 * Compact memory outside of TTank_realloc_block.
			 * Because TTank_realloc_block() inhibits compaction.
			 */
			is_compact = slim_true;
			Tank_CompactAllTanks(main_tank);
			goto retry;
		}

		/* Try to InterTankRealloc. */
		tank = main_tank;
		do {
			SLIM_TANK_VERIFY_TANK(tank);
			p = TTank_alloc_block(tank, main_tank, in_size, SLIM_FLAG_NONE, &new_block);
			if (p) {
				slim_memmove(p, p2, org_size);
				TTank_free_block(org_tank, p2, SLIM_TANK_PURGE_VHANDLE_REALLOC_INTERTANK, org_block);
				goto allocated;
			}
			tank = tank->fNext;
		} while (tank != main_tank);

		/* Try to extend. */
		tank = Tank_ExtendSubTank(in_size);
		if (tank) {
			SLIM_TANK_VERIFY_TANK(tank);
			p = TTank_alloc_block(tank, main_tank, in_size, SLIM_FLAG_NONE, &new_block);
			SLIM_ASSERT(p);
			if (p) {
				slim_memmove(p, p2, org_size);
				TTank_free_block(org_tank, p2, SLIM_TANK_PURGE_VHANDLE_REALLOC_EXTEND, org_block);
				goto allocated;
			}
			Tank_Destroy(tank);
			tank = slim_nil;
		}

		/* Try to recover. */
		if (slim_tank_memory_invoke_new_handler(in_size)) {
			goto retry;
		}

		SLIM_MEMORY_DEBUGNOTIFY(REALLOCVHANDLE, slim_nil, slim_nil, in_size, 0, 0, slim_nil, slim_nil);

		/* No way. */
		goto error_exit;
	}

allocated:
	SLIM_TANK_VERIFY_ASSERT_ADDRESS(tank, p);
	SLIM_TANK_VERIFY_ASSERT_ADDRESS(org_tank, *h);
	SLIM_MEMORY_CHECK_OVERWRITE_WRITE(p);

	/* call back, before set new info */
	SLIM_MEMORY_DEBUGNOTIFY(REALLOCVHANDLE, h, p, in_size, TTank_block_size(tank, p, new_block), 0, org_tank, tank);

	TTank_block_set_mptr(tank, p, h, new_block);
	TTank_BLOCK_SET_FROM(tank, p, from);

	*h = p;

	SLIM_TANK_VERIFY_ALL();
	Tank_DetachAllDetachableSubTanks(main_tank);
	slim_tank_memory_mutex_unlock();
	return slim_true;

error_exit:
	Tank_DetachAllDetachableSubTanks(main_tank);
	slim_tank_memory_mutex_unlock();
	return slim_false;
}

SLIM_API void
slim_tank_memory_disable_compact(slim_bool in_disable)
{
	slim_tank_memory_mutex_lock();
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_DisableCompaction) = in_disable;
	slim_tank_memory_mutex_unlock();
}

/*
 * TTank_movelo_block try to move the given block to lower address
 * if possible.
 */
static void
TTank_movelo_block(TTank *self, TTank *main_tank, slim_int in_block)
{
	TMemBlock *mp;
	slim_int sz;
	void *p;
	void *q;
	void **mptr;
	slim_int new_block;
	SLIM_TANK_ON_MEMORY_DEBUG(slim_int from);
	
	mp = &self->fHeapMap[in_block];
	SLIM_TANK_VERIFY_MEMBLOCK(self, mp);

	/* The block must be an allocated normal block. */
	SLIM_ASSERT(mp->uAllocBlock.fType == 0);

	/* If the block is not movable, return. */
	if (mp->uAllocBlock.fLockCount != 0) {
		SLIM_ASSERT(mp->uAllocBlock.fLockCount > 0);
		return;
	}

	/*
	 * Free and allocate the block to move the block to lower address.
	 * It depends on behavior of TTank_alloc_block.
	 * TTank_alloc_block must search a free block from low address.
	 */
	p = TTank_B2A(self, in_block);
	sz = mp->uAllocBlock.fSize << SLIM_MEMORY_BLOG;
	mptr = mp->uAllocBlock.fMasterPtr;
	SLIM_ASSERT(mptr);
	SLIM_TANK_ON_MEMORY_DEBUG(from = TTank_BLOCK_FROM(self, p));
	/* Free, but not purge. */
	TTank_free_block(self, p, SLIM_TANK_PURGE_NONE, in_block);
	/* Allocate. */
	q = TTank_alloc_block(self, main_tank, sz, SLIM_FLAG_NONE | SLIM_MEMORY_DONOT_COMPACTION, &new_block);
	SLIM_ASSERT(q);
	if (q != p) {
		SLIM_ASSERT(q < p);
		TTank_LOCK_BLOCK_PROTECT_DEBUG(self, q, 1);
#ifdef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
		slim_tank_memory_protect_block(p, sz, slim_true);
#endif /* defined(SLIM_CONFIG_MEMORY_PROTECT_DEBUG) */
		slim_memmove(q, p, sz);
		TTank_LOCK_BLOCK_PROTECT_DEBUG(self, q, -1);
		/* update master pointer */
		*mptr = q;
		TTank_BLOCK_SET_FROM(self, q, from);

		SLIM_MEMORY_DEBUGNOTIFY(MOVEBLOCK, p, q, (slim_int)mptr, 0, 0, self, self);
	}
	/* update master pointer (TTank_free_block update mptr) */
	TTank_block_set_mptr(self, q, mptr, new_block);
}

void
slim_tank_memory_get_free_size(slim_int *out_total_bytes, slim_int *out_longest_blocks)
{
	TTank *tank;
	TTank *main_tank = Tank_MainTank();
	slim_int block_size = 0;
	slim_int fragment_size = 0;

	tank = main_tank;
	*out_longest_blocks = 0;
	do {
		slim_int i;

		/* check normal blocks */
		for (i = tank->fHeapMap[-1].uFree.fNext; i != -1; i = tank->fHeapMap[i].uFree.fNext) {
			slim_int free_blocks = tank->fHeapMap[i].uFree.fSize;
			if (*out_longest_blocks < free_blocks) {
				*out_longest_blocks = free_blocks;
			}
			block_size += free_blocks;
		}

		/* check fragments */
		for (i = 0; i < SLIM_MEMORY_BLOG; i++) {
			slim_int frag_block = tank->fFragBlk[i];
			if (frag_block >= 0) {
				/* a free fragment is found */
				fragment_size += tank->fHeapMap[frag_block].uAllocFrag.fFree * ((1 << i) - SLIM_MEMORY_FRAGSPEC_SIZE);
			}
		}
		tank = tank->fNext;
		/*
		 * This function can be called during initialization,
		 * In that case, tank ring may not be ready.
		 * So check tank is not slim_nil here.
		 */
	} while (tank && tank != main_tank);
	*out_total_bytes = block_size * SLIM_MEMORY_BSIZE + fragment_size;
}

/* --------------------------------------------------------------------- */
/* Helper Function for Efficient Backward First-fit Compaction           */
/* --------------------------------------------------------------------- */
static slim_bool
TTank_compact_block(TTank *self, TTank *main_tank, slim_int in_next_free, slim_int in_prev_free, slim_int in_first_free_size, slim_int *inout_min_alloc_size)
{
	slim_int alloc, alloc_size, prev_free_back;
	TMemBlock *alloc_mp;

	prev_free_back = in_prev_free + self->fHeapMap[in_prev_free].uFree.fSize;
	alloc = in_next_free;
	while (alloc > prev_free_back) {
		alloc_mp = &self->fHeapMap[alloc - 1];
		if (alloc_mp->uAllocBlock.fType > 0) {
			/* fragment block, skip */
			alloc--;
		} else {
			/* allocated block */
			SLIM_ASSERT(alloc_mp->uAllocBlock.fType == 0);
			/* block size at tail (information for compaction) */
			alloc_size = alloc_mp->uAllocBlock.fSize;
			alloc -= alloc_size;
			alloc_mp = &self->fHeapMap[alloc];
			SLIM_TANK_VERIFY_MEMBLOCK(self, alloc_mp);
			SLIM_ASSERT(alloc_mp->uAllocBlock.fSize == alloc_size);
			SLIM_ASSERT(alloc_mp->uAllocBlock.fType == 0);
			if (alloc_mp->uAllocBlock.fLockCount == 0) {
				if (alloc_size <= in_first_free_size) {
					/* Found */
					TTank_movelo_block(self, main_tank, alloc);
					self->fHeapMap[alloc].uFree.fCompactHint = 0;
					return slim_true;
				}
				if (*inout_min_alloc_size > alloc_size) {
					*inout_min_alloc_size = alloc_size;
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
slim_tank_memory_compact(void)
{
	TTank *main_tank = Tank_MainTank();
	SLIM_ENTER(slim_tank_memory_compact);
	slim_tank_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;
	SLIM_TANK_VERIFY_ALL();

	/* SLIM_DP(("Memory Compaction")); */
	Tank_CompactAllTanks(main_tank);

	SLIM_TANK_VERIFY_ALL();
	Tank_DetachAllDetachableSubTanks(main_tank);
	SLIM_TANK_VERIFY_ALL();
	slim_tank_memory_mutex_unlock();
}

static void
Tank_CompactAllTanks(TTank *main_tank)
{
	TTank *tank;

	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_DisableCompaction)) {
		return;
	}

	/* Compact the main tank only (for InterTankCompaction). */
	TTank_Compact(main_tank, main_tank);

	/* InterTankCompaction. */
	Tank_InterTankCompact();

	/* Compact all tanks. */
	tank = main_tank;
	do {
		SLIM_TANK_VERIFY_TANK(tank);
		TTank_Compact(tank, main_tank);
		tank = tank->fNext;
	} while (tank != main_tank);
}

static void
TTank_Compact(TTank *self, TTank *main_tank)
{
	slim_int prev_free, next_free, first_free, first_free_size, alloc, lower_bound, upper_bound, heap_blocks;
	slim_int min_alloc_size;
	TMemBlock *alloc_mp;

	SLIM_TANK_VERIFY_ALL();

	/* If two or more free-blocks don't exist, we do nothing */
	first_free = self->fHeapMap[-1].uFree.fNext;
	if (self->fHeapMap[first_free].uFree.fNext == -1) {
		return;
	}

	heap_blocks = ((slim_byte *)self->fHeapBreak - (slim_byte *)self->fHeapBase) >> SLIM_MEMORY_BLOG;
	lower_bound = -1;
	upper_bound = heap_blocks;
	
	/* compact_hint memorizes minimum alloc-block size between prev_free and next_free */
	/* All compact_hint are initialized to 0 */
	prev_free = self->fHeapMap[-1].uFree.fPrev;
	while (prev_free != -1) {
		self->fHeapMap[prev_free].uFree.fCompactHint = 0;
		prev_free = self->fHeapMap[prev_free].uFree.fPrev;
	}

	while (lower_bound < upper_bound && self->fHeapMap[self->fHeapMap[-1].uFree.fPrev].uFree.fPrev > lower_bound) {
	compact_again:
		/* Initialization for each step */
		first_free = self->fHeapMap[-1].uFree.fNext;
		while (first_free <= lower_bound) {
			first_free = self->fHeapMap[first_free].uFree.fNext;
		}
		self->fHeapMap[first_free].uFree.fCompactHint = 0;
		first_free_size = self->fHeapMap[first_free].uFree.fSize;
		prev_free = self->fHeapMap[-1].uFree.fPrev;
		while (prev_free >= upper_bound) {
			prev_free = self->fHeapMap[prev_free].uFree.fPrev;
		}
		next_free = upper_bound;
		/* Search for alloc block such that it's size is smaller than first_free_size. */
		while(prev_free > lower_bound) {
			if (self->fHeapMap[prev_free].uFree.fCompactHint <= first_free_size) {
				/* The maximum which min_alloc_size may become. */
				min_alloc_size = heap_blocks;
				if (TTank_compact_block(self, main_tank, next_free, prev_free, first_free_size, &min_alloc_size))
				{
					goto compact_again;
				}
				if (next_free == upper_bound && min_alloc_size == heap_blocks) {
					upper_bound = prev_free;
				}
				self->fHeapMap[prev_free].uFree.fCompactHint = (slim_short)min_alloc_size;
			}
			next_free = prev_free;
			prev_free = self->fHeapMap[prev_free].uFree.fPrev;
		}
		/* Not Found */
		/* Shift alloc-blocks immediately above first_free */
		next_free = self->fHeapMap[first_free].uFree.fNext;
		alloc = first_free + self->fHeapMap[first_free].uFree.fSize;
		while (alloc < next_free) {
			alloc_mp = &self->fHeapMap[alloc];
			if (alloc_mp->uAllocBlock.fType != 0 || alloc_mp->uAllocBlock.fLockCount > 0) {
				lower_bound = first_free;
				break;
			}
			TTank_movelo_block(self, main_tank, alloc);
			alloc += self->fHeapMap[alloc].uAllocBlock.fSize;
		}
	}
	SLIM_TANK_VERIFY_ALL();
}

#ifdef SLIM_CONFIG_MEMORY_DEBUG
slim_char *
slim_tank_memory_debug_from_name(slim_word in_from, slim_int *out_len)
{
	#define CASE_OF(key, len, str) case (key): *out_len = (len); return (str)

	switch (in_from) {
	CASE_OF(SLIM_FROM_ANON, 11, SLIM_T("[anonymous]"));
	/* memory */
	CASE_OF(SLIM_MEMORY_FROM_HEADER,      20, SLIM_T("[Memory Heap Header]"));
	CASE_OF(SLIM_MEMORY_FROM_MPTR,        22, SLIM_T("[Master Pointer Block]"));
	CASE_OF(SLIM_MEMORY_FROM_TMEMNODE,    10, SLIM_T("[TMemNode]"));
	CASE_OF(SLIM_MEMORY_FROM_TPTRMEMNODE, 13, SLIM_T("[TPtrMemNode]"));
	/* coll */
	CASE_OF(SLIM_COLL_FROM_BAG,          6, SLIM_T("[TBag]"));
	CASE_OF(SLIM_COLL_FROM_SPECLIST,    11, SLIM_T("[TSpecList]"));
	CASE_OF(SLIM_COLL_FROM_OPAQUELIST,  13, SLIM_T("[TOpaqueList]"));
	CASE_OF(SLIM_COLL_FROM_SPECARRAY,   12, SLIM_T("[TSpecArray]"));
	CASE_OF(SLIM_COLL_FROM_OPAQUEARRAY, 14, SLIM_T("[TOpaqueArray]"));
	CASE_OF(SLIM_COLL_FROM_LINEARARRAY, 14, SLIM_T("[TLinearArray]"));
	CASE_OF(SLIM_COLL_FROM_FASTVARBAG,  13, SLIM_T("[TFastVarBag]"));
	CASE_OF(SLIM_COLL_FROM_VARBAG,       9, SLIM_T("[TVarBag]"));
	CASE_OF(SLIM_COLL_FROM_TREE,         7, SLIM_T("[TTree]"));
	CASE_OF(SLIM_COLL_FROM_MULTITABLE_HASH,	17, SLIM_T("[TMultiTableHash]"));
	/* string */
	CASE_OF(SLIM_STRING_FROM_TSTRING,       9, SLIM_T("[TString]"));
	CASE_OF(SLIM_STRING_FROM_TFIXEDSTRING, 14, SLIM_T("[TFixedString]"));
	CASE_OF(SLIM_STRING_FROM_TURLSTRING,   12, SLIM_T("[TURLString]"));
	CASE_OF(SLIM_STRING_FROM_TCONTENTSTRING,   16, SLIM_T("[TContentString]"));
	/* content */
	CASE_OF(SLIM_CONTENT_FROM_TCONTENT,      10, SLIM_T("[TContent]"));
	CASE_OF(SLIM_CONTENT_FROM_TCONTENTSPEC,  14, SLIM_T("[TContentSpec]"));
	CASE_OF(SLIM_CONTENT_FROM_CORESPEC,      18, SLIM_T("[TContentCoreSpec]"));
	CASE_OF(SLIM_CONTENT_FROM_THTTPCHANNEL,  14, SLIM_T("[THTTPChannel]"));
	CASE_OF(SLIM_CONTENT_FROM_TFILEPCHANNEL, 15, SLIM_T("[TFilepChannel]"));
#ifdef SLIM_CONFIG_USE_DVB_SCHEME
	CASE_OF(SLIM_CONTENT_FROM_TDVBCHANNEL, 13, SLIM_T("[TDVBChannel]"));
#endif
	CASE_OF(SLIM_CONTENT_FROM_TDATAPCHANNEL, 15, SLIM_T("[TDatapChannel]"));
	CASE_OF(SLIM_CONTENT_FROM_CONTENTBUF,    23, SLIM_T("[TContentSpec.fContent]"));
	/* guibase */
	CASE_OF(SLIM_GUIBASE_FROM_REGION,    9, SLIM_T("[TRegion]"));
	CASE_OF(SLIM_GUIBASE_FROM_PIXELMAP, 11, SLIM_T("[TPixelMap]"));
	/* http */
	CASE_OF(SLIM_HTTP_FROM_STREAM,          13, SLIM_T("[THTTPStream]"));
	CASE_OF(SLIM_HTTP_FROM_DNS_CACHE,       23, SLIM_T("[THTTPStream DNS Cache]"));
	CASE_OF(SLIM_HTTP_FROM_AUTH_CACHE,      24, SLIM_T("[THTTPStream Auth Cache]"));
	CASE_OF(SLIM_HTTP_FROM_HTTP_CACHE,      12, SLIM_T("[HTTP Cache]"));
	CASE_OF(SLIM_HTTP_FROM_RECEIVED_HEADER, 22, SLIM_T("[HTTP Received Header]"));
	CASE_OF(SLIM_HTTP_FROM_COOKIES,         14, SLIM_T("[HTTP Cookies]"));
	CASE_OF(SLIM_HTTP_FROM_CREDENTIALTMP,   21, SLIM_T("[THTTPCredentialTemp]"));
	/* ssl */
	CASE_OF(SLIM_SSL_FROM_SSL,  5, SLIM_T("[SSL]"));
	CASE_OF(SLIM_SSL_FROM_ASN1, 7, SLIM_T("[ASN.1]"));
	CASE_OF(SLIM_SSL_FROM_PKCS, 6, SLIM_T("[PKCS]"));
	/* codec */
	CASE_OF(SLIM_CODEC_FROM_GIF, 5, SLIM_T("[GIF]"));
	CASE_OF(SLIM_CODEC_FROM_PNG, 5, SLIM_T("[PNG]"));
	CASE_OF(SLIM_CODEC_FROM_MNG, 5, SLIM_T("[MNG]"));
	CASE_OF(SLIM_CODEC_FROM_JPG, 6, SLIM_T("[JPEG]"));
	CASE_OF(SLIM_CODEC_FROM_BMP, 5, SLIM_T("[BMP]"));
	CASE_OF(SLIM_CODEC_FROM_ICO, 5, SLIM_T("[ICO]"));
	/* browser */
	CASE_OF(SLIM_BROWSER_FROM_BROWSER,    10, SLIM_T("[TBrowser]"));
	CASE_OF(SLIM_BROWSER_FROM_CSSDICT,    10, SLIM_T("[TCSSDict]"));
	CASE_OF(SLIM_BROWSER_FROM_DOM,        10, SLIM_T("[TDOMBind]"));
	CASE_OF(SLIM_BROWSER_FROM_HISTORY,    17, SLIM_T("[TBrowserHistory]"));
	CASE_OF(SLIM_BROWSER_FROM_PAGE_DEPOT, 12, SLIM_T("[TPageDepot]"));
	/* netdoc */
	CASE_OF(SLIM_NETDOC_FROM_DOC_TREE, 10, SLIM_T("[TDocTree]"));
	/* layout */
	CASE_OF(SLIM_LAYOUT_FROM_PAGE_LAYOUT,   13, SLIM_T("[TPageLayout]"));
	CASE_OF(SLIM_LAYOUT_FROM_ELEMENT_STYLE, 15, SLIM_T("[TElementStyle]"));
	CASE_OF(SLIM_LAYOUT_FROM_BOX_TREE,      14, SLIM_T("[THTMLBoxTree]"));
	CASE_OF(SLIM_LAYOUT_FROM_EDITOR,        13, SLIM_T("[TPageEditor]"));
	/* wave */
	CASE_OF(SLIM_WAVE_FROM_WND,        10, SLIM_T("[WAVE Wnd]"));
	CASE_OF(SLIM_WAVE_FROM_GRAPHICS,   15, SLIM_T("[WAVE Graphics]"));
	CASE_OF(SLIM_WAVE_FROM_EVENT,      12, SLIM_T("[WAVE Event]"));
	CASE_OF(SLIM_WAVE_FROM_TIMER,      12, SLIM_T("[WAVE Timer]"));
	CASE_OF(SLIM_WAVE_FROM_CURSOR,     13, SLIM_T("[WAVE Cursor]"));
	CASE_OF(SLIM_WAVE_FROM_COMPO_LIST, 16, SLIM_T("[WAVE ListCompo]"));
	/* js */
	CASE_OF(SLIM_JS_FROM_JS,                4, SLIM_T("[JS]"));
	CASE_OF(SLIM_JS_FROM_TJSSTRING,        11, SLIM_T("[TJSString]"));
	CASE_OF(SLIM_JS_FROM_TJSLISTCONTAINER, 18, SLIM_T("[TJSListContainer]"));
	/* regexp */
	CASE_OF(SLIM_REGEXP_FROM_REGEXP, 8, SLIM_T("[RegExp]"));
	/* nsplugin */
	CASE_OF(SLIM_NSPLUGIN_FROM_BROWSER, 18, SLIM_T("[NSPlugin Browser]"));
	CASE_OF(SLIM_NSPLUGIN_FROM_PLUGIN,  17, SLIM_T("[NSPlugin Plugin]"));
#ifdef SLIM_CONFIG_LOOM
	CASE_OF(SLIM_LOOM_FROM_JSCLASS,                   14, SLIM_T("[Loom JSClass]"));
	CASE_OF(SLIM_LOOM_FROM_JSCONTEXT,                 16, SLIM_T("[Loom JSContext]"));
	CASE_OF(SLIM_LOOM_FROM_JSTHREAD,                  15, SLIM_T("[Loom JSThread]"));
	CASE_OF(SLIM_LOOM_FROM_JSTHREAD_PARSE,            21, SLIM_T("[Loom JSThread PARSE]"));
	CASE_OF(SLIM_LOOM_FROM_JSTHREAD_PROGRESS,         24, SLIM_T("[Loom JSThread PROGRESS]"));
	CASE_OF(SLIM_LOOM_FROM_OBJECT,                    15, SLIM_T("[Loom JSObject]"));
	CASE_OF(SLIM_LOOM_FROM_OBJECT_GET,                19, SLIM_T("[Loom JSObject Get]"));
	CASE_OF(SLIM_LOOM_FROM_OBJECT_GETSSW,             22, SLIM_T("[Loom JSObject GetSSW]"));
	CASE_OF(SLIM_LOOM_FROM_OBJECT_INVOKEGETSS,        27, SLIM_T("[Loom JSObject InvokeGetSS]"));
	CASE_OF(SLIM_LOOM_FROM_OBJECT_PUTSSW,             22, SLIM_T("[Loom JSObject PutSSW]"));
	CASE_OF(SLIM_LOOM_FROM_OBJECT_PUTSS,              21, SLIM_T("[Loom JSObject PutSS]"));
	CASE_OF(SLIM_LOOM_FROM_OBJECT_PUTSSSS,            23, SLIM_T("[Loom JSObject PutSSSS]"));
	CASE_OF(SLIM_LOOM_FROM_CCODEOBJECT,               18, SLIM_T("[Loom CCodeObject]"));
	CASE_OF(SLIM_LOOM_FROM_DELAYCCODEOBJECT,          23, SLIM_T("[Loom DelayCCodeObject]"));
	CASE_OF(SLIM_LOOM_FROM_OBJOBJ,                    13, SLIM_T("[Loom ObjObj]"));
	CASE_OF(SLIM_LOOM_FROM_OBJOBJ_DOM_GETOWNREFK,     22, SLIM_T("[Loom ObjObj DOM RefK]"));
	CASE_OF(SLIM_LOOM_FROM_OBJOBJ_DOM_GETOWNREF,      21, SLIM_T("[Loom ObjObj DOM Ref]"));
	CASE_OF(SLIM_LOOM_FROM_OBJOBJ_GETOWNREFK,         18, SLIM_T("[Loom ObjObj RefK]"));
	CASE_OF(SLIM_LOOM_FROM_OBJOBJ_GETOWNREF,          17, SLIM_T("[Loom ObjObj Ref]"));
	CASE_OF(SLIM_LOOM_FROM_OBJOBJ_DEFINEGETTERSETTER, 26, SLIM_T("[Loom ObjObj GetterSetter]"));
	CASE_OF(SLIM_LOOM_FROM_ERROROBJECT,               18, SLIM_T("[Loom ErrorObject]"));
	CASE_OF(SLIM_LOOM_FROM_DATEOBJECT,		          17, SLIM_T("[Loom DateObject]"));
	CASE_OF(SLIM_LOOM_FROM_FUNCTIONOBJECT,            21, SLIM_T("[Loom FunctionObject]"));
	CASE_OF(SLIM_LOOM_FROM_STRING,                    15, SLIM_T("[Loom JSString]"));
	CASE_OF(SLIM_LOOM_FROM_STRING_FORMAT,             22, SLIM_T("[Loom JSString Format]"));
	CASE_OF(SLIM_LOOM_FROM_CELLFUNCTION,              19, SLIM_T("[Loom CellFunction]"));
	CASE_OF(SLIM_LOOM_FROM_CELLFRAMEUSERDATA,         24, SLIM_T("[Loom CellFrameUserData]"));
	CASE_OF(SLIM_LOOM_FROM_PROGRESSIVEMETHOD,         24, SLIM_T("[Loom ProgressiveMethod]"));
	CASE_OF(SLIM_LOOM_FROM_PROGRESSIVEPROPERTY,       22, SLIM_T("[Loom ProgressiveProp]"));
	CASE_OF(SLIM_LOOM_FROM_STRING_UTF16,              20, SLIM_T("[Loom String(UTF16)]"));
	CASE_OF(SLIM_LOOM_FROM_STRING_ARCHCHARSET,        19, SLIM_T("[Loom String(Arch)]"));
#endif /* end SLIM_CONFIG_LOOM */
	/* debug */
	CASE_OF(SLIM_FROM_DEBUG, 7, SLIM_T("[Debug]"));
	/* otherwise */
	default:
		*out_len = 2; return SLIM_T("[]");
	}
}
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */

#ifdef SLIM_CONFIG_MEMORY_DEBUG
slim_char *
slim_tank_memory_debug_from_name_array(slim_word in_from)
{
	slim_char *p, *q;
	slim_int i, len;
	slim_word from;
	slim_int total_len = 0;

	p = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFromName)[0];
	for (i = 0; i < 4; i++){
		if (in_from == 0) {
			break;
		}
		from = (in_from & 0xFF);
		q =  slim_tank_memory_debug_from_name(from, &len);
		if (SLIM_MEMORY_DEBUG_FROM_NAME_MAX <= total_len + len) {
			break;
		} else if (len > 0) {
			slim_memcpy(p, q, len);
			p += len;
			total_len += len;
		}
		in_from >>= 8;
	}
	*p = 0;
	return &SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFromName)[0];
}
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */

#ifdef SLIM_CONFIG_DEBUG
static void
TTank_debug_dump_alloc(TTank *self, slim_int in_block, slim_bool in_showfrag, slim_bool in_showstring)
{
	slim_byte *addr, fragmap[SLIM_MEMORY_BSIZE];
	slim_int type, sz, lock, i;
	slim_word from;
	slim_char *name;
	
	SLIM_INT_UNINITIALIZE(lock);
	SLIM_PTR_UNINITIALIZE(name);

	addr = TTank_B2A(self, in_block);
	type = self->fHeapMap[in_block].uAllocBlock.fType;
	from = SLIM_FROM_ANON;
	if (type < 0) {
		/* free */
		SLIM_ASSERT(slim_false);
		return;
	} else if (type == 0) {
		/* normal blocks */
		sz = self->fHeapMap[in_block].uAllocBlock.fSize << SLIM_MEMORY_BLOG;
		lock = self->fHeapMap[in_block].uAllocBlock.fLockCount;
		name = SLIM_T("[unknown]");
		SLIM_TANK_ON_MEMORY_DEBUG(from = self->fHeapMap[in_block].uAllocBlock.fFrom);
		SLIM_TANK_ON_MEMORY_DEBUG(name = slim_tank_memory_debug_from_name_array(from));
	}else{
		/* fragment */
		sz = SLIM_MEMORY_BSIZE;
	}
	if (type == 0){
		SLIM_DP(("#0x%08X--(%dK)--0x%08X: LOCK=%d %s", addr, sz / 1024, addr + sz - 1, lock, name));
	}else{
		SLIM_DP(("*0x%08X--(%dK)--0x%08X: FRAG=%d USED=%d/%d", addr, sz / 1024, addr + sz - 1, 1 << type,
			sz / (1 << type) - self->fHeapMap[in_block].uAllocFrag.fFree, sz / (1 << type)));
		if (in_showfrag){
			slim_int free_frag_off;
			slim_memset(fragmap, 1, sizeof(fragmap));
			/* All fragments after fToBeSplit are free */
			free_frag_off = self->fHeapMap[in_block].uAllocFrag.fToBeSplit;
			if (free_frag_off) {
				slim_memset(&fragmap[free_frag_off / (1 << type)], 0, (SLIM_MEMORY_BSIZE - free_frag_off) / (1 << type));
			}
			/* Free fragment list entries are free */
			free_frag_off = self->fHeapMap[in_block].uAllocFrag.fFreeList;
			while (free_frag_off >= 0) {
				fragmap[free_frag_off / (1 << type)] = 0;
				SLIM_TANK_ON_MEMORY_DEBUG(SLIM_ASSERT(((TMemFragList*)(addr + free_frag_off))->fFragType == SLIM_MEMORY_FRAGTYPE_FREE));
				free_frag_off = ((TMemFragList*)(addr + free_frag_off))->fNext;
			}
			for (i = 0; i < SLIM_MEMORY_BSIZE / (1 << type); i++){
				if (fragmap[i]){
					name = SLIM_T("[unknown]");
					SLIM_TANK_ON_MEMORY_DEBUG(from = ((TMemFragSpec *)(addr + (1 << type) * i))->fFrom);
					SLIM_TANK_ON_MEMORY_DEBUG(name = slim_tank_memory_debug_from_name_array(from));
					SLIM_DPW(("   -0x%08X--0x%08X: ", addr + (1 << type) * i, addr + (1 << type) * (i + 1) - 1));
					if (in_showstring){
						slim_char *str_addr;
						str_addr = addr + (1 << type) * i + SLIM_MEMORY_FRAGSPEC_SIZE;
						if ((from & 0xFF) == SLIM_STRING_FROM_TSTRING){
							SLIM_DP(("%s \"%s\"", name, str_addr));
						}else if ((from & 0xFF) == SLIM_STRING_FROM_TFIXEDSTRING){
#ifndef SLIM_CONFIG_FIXEDSTRING_REPLACE_STRING /* TODO: Check what this flag means */
#ifdef SLIM_STRING_H  /* TODO: Check what this flag means */
							iTFixedString *fs = (iTFixedString *)str_addr;
							SLIM_DP(("%s (refcount %d) \"%s\"", name, fs->fRefCount, &fs->fString[0]));
#endif /* defined(SLIM_STRING_H) */
#else /* defined(SLIM_CONFIG_FIXEDSTRING_REPLACE_STRING) */
							SLIM_DP(("%s \"%s\"", name, str_addr));
#endif /* defined(SLIM_CONFIG_FIXEDSTRING_REPLACE_STRING) */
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
#endif /* defined(SLIM_CONFIG_DEBUG) */

#ifdef SLIM_CONFIG_DEBUG
static void
TTank_debug_dump_free(TTank *self, slim_int in_block)
{
	slim_byte *addr;
	slim_int sz;

	addr = TTank_B2A(self, in_block);
	sz = self->fHeapMap[in_block].uFree.fSize << SLIM_MEMORY_BLOG;
	SLIM_DP((" 0x%08X--(%dK)--0x%08X: FREE", addr, sz / 1024, addr + sz - 1));
}
#endif /* defined(SLIM_CONFIG_DEBUG) */

#ifdef SLIM_CONFIG_DEBUG
static void
TTank_debug_dump_x(TTank *self, slim_bool in_showfrag, slim_bool in_showstring)
{
	slim_int heap_blocks, prev, next, block;

	SLIM_DP(("*** Memory Map ***"));
	heap_blocks = ((slim_byte *)self->fHeapBreak - (slim_byte *)self->fHeapBase) >> SLIM_MEMORY_BLOG;
	prev = -1;
	for (;;){
		next = self->fHeapMap[prev].uFree.fNext;
		if (prev != -1) {
			block = prev + self->fHeapMap[prev].uFree.fSize;
		} else {
			block = 0;
		}
		while (block != next && block < heap_blocks) {
			TTank_debug_dump_alloc(self, block, in_showfrag, in_showstring);
			if (self->fHeapMap[block].uAllocBlock.fType == 0) {
				block += self->fHeapMap[block].uAllocBlock.fSize;
			} else {
				block ++;
			}
		}
		if (next == -1) {
			break;
		}
		TTank_debug_dump_free(self, next);
		prev = next;
	}
	SLIM_DP(("******************"));
}
#endif /* defined(SLIM_CONFIG_DEBUG) */

#ifdef SLIM_CONFIG_DEBUG
void
slim_tank_memory_debug_dump(slim_bool in_showfrag)
{
	TTank *main_tank = Tank_MainTank();
	TTank *tank = main_tank;
	do {
		TTank_debug_dump_x(tank, in_showfrag, slim_false);
		tank = tank->fNext;
	} while (tank != main_tank);
}
#endif /* defined(SLIM_CONFIG_DEBUG) */

#ifdef SLIM_CONFIG_DEBUG
void
slim_tank_memory_debug_dump_string(slim_bool in_showfrag)
{
	TTank *main_tank = Tank_MainTank();
	TTank *tank = main_tank;
	do {
		TTank_debug_dump_x(tank, in_showfrag, slim_true);
		tank = tank->fNext;
	} while (tank != main_tank);
}
#endif /* defined(SLIM_CONFIG_DEBUG) */

#ifdef SLIM_CONFIG_MEMORY_DEBUG

/* not SLIM_API */
void *
slim_tank_memory_debug_memory_to_tank(void *in_addr)
{
	TTank *tank = Tank_MemoryToTank(in_addr);
	if (!tank) {
		SLIM_DP(("slim_tank_memory_debug_memory_to_tank: in_addr = 0x%x: invalid tank = 0x%x", in_addr, tank));
	}
	return (void *)tank;
}

/* not SLIM_API */
void *
slim_tank_memory_debug_next_tank(void *in_tank)
{
	return ((TTank *)in_tank)->fNext;
}

/* not SLIM_API */
slim_bool
slim_tank_memory_debug_get_tanknum(void *in_tank, slim_int *out_tanknum, slim_int *out_alltanknum)
{
	slim_bool found = slim_false;
	TTank *main_tank = Tank_MainTank();
	TTank *tank = main_tank;
	slim_int tanknum = 0;

	SLIM_ASSERT(out_tanknum);
	SLIM_ASSERT(out_alltanknum);
	do {
		if (!tank) {
			/*
			 * This function can be called
			 * when the ring of tanks is not properly constructed yet.
			 * In that case, return slim_false (error).
			 */
			return slim_false;
		}
		if (tank == in_tank) {
			*out_tanknum = tanknum;
			SLIM_ASSERT(!found);
			found = slim_true;
			/* Do not break here. */
		}
		tanknum++;
		tank = tank->fNext;
	} while (tank != main_tank);
	*out_alltanknum = tanknum;
	return found;
}

slim_word
slim_tank_memory_debug_from(void *in_addr)
{
	TTank *tank = Tank_MemoryToTank(in_addr);

	SLIM_ASSERT(tank);
	return TTank_debug_from(tank, in_addr);
}

static slim_word
TTank_debug_from(TTank *self, void *in_addr)
{
	slim_int block, type;
	slim_word from;

	block = TTank_A2B(self, in_addr);
	type = self->fHeapMap[block].uAllocBlock.fType;
	if (type == 0) {
		from = self->fHeapMap[block].uAllocBlock.fFrom;
	} else {
		from = ((TMemFragSpec *)((slim_byte *)in_addr - SLIM_MEMORY_FRAGSPEC_SIZE))->fFrom;
	}
	return from;
}


slim_bool
slim_tank_memory_debug_from_equal(slim_word in_from, slim_int in_from_element)
{
	return (((in_from & 0xff) == in_from_element) ||
			(((in_from >> 8) & 0xff) == in_from_element) ||
			(((in_from >> 16) & 0xff) == in_from_element) ||
			(((in_from >> 24) & 0xff) == in_from_element));
}

SLIM_API void 
slim_tank_memory_debug_set_notify_proc(SLIM_MemoryAllocFreeDebugNotifyProc in_proc)
{
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryAllocFreeDebugNotifyProc) = in_proc;
}

void
slim_tank_memory_debug_set_random_alloc_failure_proc(Slim_MemoryRandomAllocFailureProc in_proc)
{
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryRandomAllocFailureProc) = in_proc;
}

slim_bool
slim_tank_memory_debug_is_alloc_failure(void)
{
	Slim_MemoryRandomAllocFailureProc proc;
	SLIM_MEMORY_CHECKLOCATE;

	proc = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryRandomAllocFailureProc);

	return (proc != slim_nil) && ((*proc)());
}

struct TTankMemBlockCount_ {
	slim_word fFrom;
	slim_int fSize;
	slim_int fNum;
};
typedef struct TTankMemBlockCount_ TTankMemBlockCount;

#define SLIM_TANK_MEMORY_MAX_COUNTBUF 256

static void
slim_tank_memory_debugout_buf_append(TTankMemBlockCount *in_buf, slim_int *inout_used,
	slim_word in_from, slim_int in_size)
{
	slim_int used, i;
	TTankMemBlockCount *item;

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
	} else if (i < SLIM_TANK_MEMORY_MAX_COUNTBUF) {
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
slim_tank_memory_debugout_statistics(void)
{
	slim_byte *addr;
	TMemBlock *mp;
	TTankMemBlockCount *item;
	TTankMemBlockCount buf[SLIM_TANK_MEMORY_MAX_COUNTBUF];
	TMemFragSpec *frag;
	slim_int used, type, i, size, free_frag_off, fragment_size, max_i, j, block, heap_blocks;
	slim_word from;
	slim_byte fragmap[SLIM_MEMORY_BSIZE];
	slim_char *name;
	TTank *main_tank = Tank_MainTank();
	TTank *tank = main_tank;

	buf[0].fFrom = 0;
	buf[0].fNum = 0;
	buf[0].fSize = 0;
	used = 1;

	/* tank loop */
	do {
		SLIM_TANK_VERIFY_TANK(tank);
		heap_blocks = ((slim_byte *)tank->fHeapBreak - (slim_byte *)tank->fHeapBase) >> SLIM_MEMORY_BLOG;
		/* collect */
		for(block = 0; block < heap_blocks;) {
			addr = TTank_B2A(tank, block);
			mp = &tank->fHeapMap[block];
			SLIM_TANK_VERIFY_MEMBLOCK(tank, mp);
			type = mp->uAllocBlock.fType;
			if (type < 0) {
				/* free block */
				block += mp->uFree.fSize;
			} else if (type == 0) {
				/* alloc block */
				from = mp->uAllocBlock.fFrom;
				size = mp->uAllocBlock.fSize;
				slim_tank_memory_debugout_buf_append(&buf[0], &used, from, size * SLIM_MEMORY_BSIZE);
				block += size;
			} else {
				/* fragment */
				fragment_size = (1 << type);
				slim_memset(&fragmap[0], 1, sizeof(fragmap));
				/* All fragments after fToBeSplit are free */
				free_frag_off = mp->uAllocFrag.fToBeSplit;
				if (free_frag_off >= 0) {
					slim_memset(&fragmap[free_frag_off / fragment_size], 0, (SLIM_MEMORY_BSIZE - free_frag_off) / fragment_size);
				}
				/* Free fragment list entries are free */
				free_frag_off = mp->uAllocFrag.fFreeList;
				while (free_frag_off >= 0) {
					fragmap[free_frag_off / fragment_size] = 0;
					SLIM_TANK_ON_MEMORY_DEBUG(SLIM_ASSERT(((TMemFragList*)(addr + free_frag_off))->fFragType == SLIM_MEMORY_FRAGTYPE_FREE));
					free_frag_off = ((TMemFragList*)(addr + free_frag_off))->fNext;
				}
				for (i = 0; i < SLIM_MEMORY_BSIZE / fragment_size; i++){
					if (fragmap[i]){
						frag = (TMemFragSpec *)(addr + fragment_size * i);
						from = frag->fFrom;
						size = fragment_size;
						slim_tank_memory_debugout_buf_append(&buf[0], &used, from, size);
					}
				}
				block++;
			}
		}
		tank = tank->fNext;
	} while (tank && tank != main_tank);

	/* sort */
	for(i = 1; i < used - 1; i++) {
		max_i = i;
		for(j = i + 1; j < used; j++) {
			if (buf[max_i].fSize < buf[j].fSize) {
				max_i = j;
			}
		}
		if (max_i != i) {
			TTankMemBlockCount tmp;
			slim_memcpy(&tmp, &buf[max_i], sizeof(TTankMemBlockCount));
			slim_memcpy(&buf[max_i], &buf[i], sizeof(TTankMemBlockCount));
			slim_memcpy(&buf[i], &tmp, sizeof(TTankMemBlockCount));
		}
	}
	/* dump */
	for(i = used - 1; i >= 1; i--) {
		item = &buf[i];
		name = slim_tank_memory_debug_from_name_array(item->fFrom);
		SLIM_DP(("size = %8d, num = %4d, from = %s", item->fSize, item->fNum, name));
	}
	item = &buf[0];
	SLIM_DP(("size = %8d, num = %4d, TOTAL", item->fSize, item->fNum));
}

#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */

#if defined(SLIM_CONFIG_MULTITHREAD) || defined(SLIM_CONFIG_MEMORY_PROTECT_DEBUG)

slim_int
slim_tank_handle_peek_int(slim_handle in_handle, slim_int in_offset)
{
	slim_byte *p;
	slim_int val;
	p = slim_tank_handle_lock(in_handle);
	val = *(slim_int*)(p + in_offset);
#ifdef SLIM_CONFIG_INLINE_slim_tank_handle_unlock_x
	slim_tank_handle_unlock_x(in_handle);
#else
	slim_tank_handle_unlock(in_handle);
#endif
	return val;
}

slim_short
slim_tank_handle_peek_short(slim_handle in_handle, slim_int in_offset)
{
	slim_byte *p;
	slim_short val;
	p = slim_tank_handle_lock(in_handle);
	val = *(slim_short*)(p + in_offset);
#ifdef SLIM_CONFIG_INLINE_slim_tank_handle_unlock_x
	slim_tank_handle_unlock_x(in_handle);
#else
	slim_tank_handle_unlock(in_handle);
#endif
	return val;
}

slim_pix
slim_tank_handle_peek_pix(slim_handle in_handle, slim_int in_offset)
{
	slim_byte *p;
	slim_pix val;
	p = slim_tank_handle_lock(in_handle);
	val = *(slim_pix*)(p + in_offset);
#ifdef SLIM_CONFIG_INLINE_slim_tank_handle_unlock_x
	slim_tank_handle_unlock_x(in_handle);
#else
	slim_tank_handle_unlock(in_handle);
#endif
	return val;
}

slim_handle
slim_tank_handle_peek_handle(slim_handle in_handle, slim_int in_offset)
{
	slim_byte *p;
	slim_handle val;
	p = slim_tank_handle_lock(in_handle);
	val = *(slim_handle*)(p + in_offset);
#ifdef SLIM_CONFIG_INLINE_slim_tank_handle_unlock_x
	slim_tank_handle_unlock_x(in_handle);
#else
	slim_tank_handle_unlock(in_handle);
#endif
	return val;
}

slim_vhandle
slim_tank_handle_peek_vhandle(slim_handle in_handle, slim_int in_offset)
{
	slim_byte *p;
	slim_vhandle val;
	p = slim_tank_handle_lock(in_handle);
	val = *(slim_vhandle*)(p + in_offset);
#ifdef SLIM_CONFIG_INLINE_slim_tank_handle_unlock_x
	slim_tank_handle_unlock_x(in_handle);
#else
	slim_tank_handle_unlock(in_handle);
#endif
	return val;
}

void *
slim_tank_handle_peek_ptr(slim_handle in_handle, slim_int in_offset)
{
	slim_byte *p;
	void *val;
	p = slim_tank_handle_lock(in_handle);
	val = *(void**)(p + in_offset);
#ifdef SLIM_CONFIG_INLINE_slim_tank_handle_unlock_x
	slim_tank_handle_unlock_x(in_handle);
#else
	slim_tank_handle_unlock(in_handle);
#endif
	return val;
}

slim_opaque
slim_tank_handle_peek_opaque(slim_handle in_handle, slim_int in_offset)
{
	slim_byte *p;
	slim_opaque val;
	p = slim_tank_handle_lock(in_handle);
	val = *(slim_opaque*)(p + in_offset);
#ifdef SLIM_CONFIG_INLINE_slim_tank_handle_unlock_x
	slim_tank_handle_unlock_x(in_handle);
#else
	slim_tank_handle_unlock(in_handle);
#endif
	return val;
}

slim_int
slim_tank_vhandle_peek_int(slim_vhandle in_vhandle, slim_int in_offset)
{
	slim_byte *p;
	slim_int val;
	p = slim_tank_vhandle_lock(in_vhandle);
	val = *(slim_int*)(p + in_offset);
	slim_tank_vhandle_unlock(in_vhandle);
	return val;
}

slim_short
slim_tank_vhandle_peek_short(slim_vhandle in_vhandle, slim_int in_offset)
{
	slim_byte *p;
	slim_short val;
	p = slim_tank_vhandle_lock(in_vhandle);
	val = *(slim_short*)(p + in_offset);
	slim_tank_vhandle_unlock(in_vhandle);
	return val;
}

slim_pix
slim_tank_vhandle_peek_pix(slim_vhandle in_vhandle, slim_int in_offset)
{
	slim_byte *p;
	slim_pix val;
	p = slim_tank_vhandle_lock(in_vhandle);
	val = *(slim_pix*)(p + in_offset);
	slim_tank_vhandle_unlock(in_vhandle);
	return val;
}

slim_handle
slim_tank_vhandle_peek_handle(slim_vhandle in_vhandle, slim_int in_offset)
{
	slim_byte *p;
	slim_handle val;
	p = slim_tank_vhandle_lock(in_vhandle);
	val = *(slim_handle*)(p + in_offset);
	slim_tank_vhandle_unlock(in_vhandle);
	return val;
}

slim_vhandle
slim_tank_vhandle_peek_vhandle(slim_vhandle in_vhandle, slim_int in_offset)
{
	slim_byte *p;
	slim_vhandle val;
	p = slim_tank_vhandle_lock(in_vhandle);
	val = *(slim_vhandle*)(p + in_offset);
	slim_tank_vhandle_unlock(in_vhandle);
	return val;
}

void *
slim_tank_vhandle_peek_ptr(slim_vhandle in_vhandle, slim_int in_offset)
{
	slim_byte *p;
	void *val;
	p = slim_tank_vhandle_lock(in_vhandle);
	val = *(void**)(p + in_offset);
	slim_tank_vhandle_unlock(in_vhandle);
	return val;
}

slim_opaque
slim_tank_vhandle_peek_opaque(slim_vhandle in_vhandle, slim_int in_offset)
{
	slim_byte *p;
	slim_opaque val;
	p = slim_tank_vhandle_lock(in_vhandle);
	val = *(slim_opaque*)(p + in_offset);
	slim_tank_vhandle_unlock(in_vhandle);
	return val;
}

#endif /* defined(SLIM_CONFIG_MULTITHREAD) || defined(SLIM_CONFIG_MEMORY_PROTECT_DEBUG) */

/*
 * Set TTankPeerProcs to the tank memory module.
 * This function must be called after slim_memory_initialize.
 * This function returns slim_false if error.
 */

SLIM_API void
slim_tank_set_peer_procs(TTankPeerProcs *in_peer_procs)
{
	SLIM_ENTER(slim_tank_set_peer_procs);
	slim_tank_memory_mutex_lock();

	SLIM_ASSERT(in_peer_procs);

	SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankPeerProcs) = *in_peer_procs;

	slim_tank_memory_mutex_unlock();
}

SLIM_API void
slim_tank_set_tank_info(TTankInfo *in_tank_info)
{
	SLIM_ENTER(slim_tank_set_tank_info);
	slim_tank_memory_mutex_lock();
	SLIM_TANK_VERIFY_ALL();

	SLIM_ASSERT(in_tank_info);
	SLIM_ASSERT(in_tank_info->fMinSubTankBytes >= 0);
	SLIM_ASSERT(in_tank_info->fMaxTotalBytes >= 0);

	SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankInfo) = *in_tank_info;

	SLIM_TANK_VERIFY_ALL();
	slim_tank_memory_mutex_unlock();
}

SLIM_API void
slim_tank_get_tank_info(TTankInfo *out_tank_info)
{
	SLIM_ENTER(slim_tank_get_tank_info);
	slim_tank_memory_mutex_lock();
	SLIM_TANK_VERIFY_ALL();

	*out_tank_info = SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankInfo);
	
	SLIM_TANK_VERIFY_ALL();
	slim_tank_memory_mutex_unlock();
}

/*
 * Attach an area (in_start <= x < in_start + in_len) as a new tank.
 * The area is rounded by SLIM_MEMORY_BSIZE.
 * The area is also aligned to SLIM_MEMORY_BSIZE.
 * The area must not be overlapped into other tanks.
 */

SLIM_API TAttachTank
slim_tank_attach(void *in_start, slim_int in_len)
{
	TTank *tank;
	slim_byte *from = SLIM_ROUNDUP_A_P2((slim_byte*)in_start, SLIM_MEMORY_BSIZE);
	slim_byte *to = SLIM_ROUNDDOWN_A_P2((slim_byte*)in_start + in_len, SLIM_MEMORY_BSIZE);
	slim_int len = to - from;

	SLIM_ENTER(slim_tank_attach);
	slim_tank_memory_mutex_lock();
	SLIM_TANK_VERIFY_ALL();

	/* Create a tank. */
	tank = Tank_CreateByArea(from, len, slim_false /* a sub tank */, slim_false /* not free on destroy */);
	if (!tank) {
		goto error_exit;
	}

	SLIM_TANK_VERIFY_ALL();
	slim_tank_memory_mutex_unlock();
	return (TAttachTank)tank;

error_exit:
	SLIM_TANK_VERIFY_ALL();
	slim_tank_memory_mutex_unlock();
	return slim_nil;
}

SLIM_API slim_bool
slim_tank_detach(TAttachTank in_tank)
{
	TTank *tank = (TTank *)in_tank;

	SLIM_ENTER(slim_tank_detach);
	slim_tank_memory_mutex_lock();
	SLIM_TANK_VERIFY_ALL();

	/* Check if the tank is detachable. */
	if (!TTank_IsDetachable(tank)) {
		SLIM_DP(("slim_tank_detach: tank [%08X] is not detachable.", in_tank));
		goto error_exit;
	}

	/* Destroy the tank. */
	Tank_Destroy(tank);

	SLIM_TANK_VERIFY_ALL();
	slim_tank_memory_mutex_unlock();
	return slim_true;

error_exit:
	SLIM_TANK_VERIFY_ALL();
	slim_tank_memory_mutex_unlock();
	return slim_false;
}

/* Local functions */

/*
 * Tank_CreateByArea creates a new tank using the given area,
 * and attaches it to the tank list.
 * TTank structure of a sub tank is allocated at the tail of the area.
 */

static TTank*
Tank_CreateByArea(void *in_start, slim_int in_len, slim_bool in_main_tank, slim_bool in_free_heap_on_destroy)
{
	TTank *tank = slim_nil;
	/* size does not include sizeof(TTank) */
	slim_int size;

	if (in_main_tank) {
		/* The main tank: TTank is globally allocated. */
		tank = Tank_MainTank();
		size = in_len;
	} else {
		/* A sub tank: TTank is at the tail of the heap. */
		tank = SLIM_ROUNDDOWN_A_P2((slim_byte *)in_start + in_len - sizeof(TTank), SLIM_CONFIG_CC_STRUCTALIGN);
		size = (slim_byte *)tank - (slim_byte *)in_start;
	}

	/* Check total size. */
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankInfo).fMaxTotalBytes > 0) {
		if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_TotalBytes) + in_len > SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankInfo).fMaxTotalBytes) {
			/* SLIM_DP(("Exceeds fMaxTotalBytes = %d", SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankInfo).fMaxTotalBytes)); */
			return slim_nil;
		}
	}

	/* Notify before TTank_init_heap */
	SLIM_MEMORY_DEBUGNOTIFY(CREATETANK, 0, 0, 0, 0, 0, tank, slim_nil);

	/* Initialize the tank. */
	if (!TTank_init_heap(tank, in_start, size, in_main_tank, in_len)) {
		SLIM_MEMORY_DEBUGNOTIFY(DESTROYTANK, 0, 0, 0, 0, 0, tank, slim_nil);
		return slim_nil;
	}
	TTank_init_mptr(tank, in_main_tank);

	/* Attach the tank. */
	if (!TTank_Attach(tank, in_main_tank, in_free_heap_on_destroy)) {
		/* Attach fail, finalize the tank. */
		TTank_fini_mptr(tank, in_main_tank);
		TTank_fini_heap(tank, in_main_tank);
		SLIM_MEMORY_DEBUGNOTIFY(DESTROYTANK, 0, 0, 0, 0, 0, tank, slim_nil);
		return slim_nil;
	}

	/* Tank is created and attached. Increase total size with given length. */
	SLIM_ASSERT(tank->fTankAreaBytes == in_len);
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_TotalBytes) += in_len;

	return tank;
}

/*
 * Tank_CreateByLength creates a new tank using the given length,
 * and attaches it to the tank list.
 * in_len is directly passed to TankPeerAllocProc
 */

static TTank*
Tank_CreateByLength(slim_int in_len)
{
	TTank *tank = slim_nil;
	void *heap = slim_nil;
	TTankPeerProcs *peers = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankPeerProcs);
	TankPeerAllocProc allocProc = peers->fTankPeerAllocProc;
	TankPeerFreeProc freeProc = peers->fTankPeerFreeProc;

	/* TTankPeerProcs is not set. */
	if (!allocProc || !freeProc) {
		return slim_nil;
	}

	/* Check total size. */
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankInfo).fMaxTotalBytes > 0) {
		if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_TotalBytes) + in_len > SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankInfo).fMaxTotalBytes) {
			/* SLIM_DP(("Exceeds fMaxTotalBytes = %d", SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankInfo).fMaxTotalBytes)); */
			return slim_nil;
		}
	}

	/* Allocate a heap */
	heap = (*allocProc)(in_len);
	if (!heap) {
		return slim_nil;
	}

	/* Create and attach a tank */
	tank = Tank_CreateByArea(heap, in_len, slim_false /* a sub tank */, slim_true /* free on destroy */);
	if (!tank) {
		(*freeProc)(heap);
		return slim_nil;
	}

	return tank;
}

static void
Tank_Destroy(TTank *in_tank)
{
	/* If main tank, all other tanks must be destroyed beforehand. */
	slim_bool is_main_tank = (in_tank == Tank_MainTank());

	/* Decrease the total size. */
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_TotalBytes) -= in_tank->fTankAreaBytes;
	SLIM_ASSERT(SLIM_RESOLVE_GLOBAL_VAR(gSlim_TotalBytes) >= 0);

	/* Detach the tank. */
	TTank_Detach(in_tank);

	/* Finalize tank. */
	TTank_fini_mptr(in_tank, is_main_tank);
	TTank_fini_heap(in_tank, is_main_tank);

	SLIM_MEMORY_DEBUGNOTIFY(DESTROYTANK, 0, 0, 0, 0, 0, in_tank, slim_nil);
}

/*
 * TTank_Attach attaches the given tank to the existing tank list.
 */

static slim_bool
TTank_Attach(TTank *self, slim_bool in_main_tank, slim_bool in_free_heap_on_destroy)
{
	TTank *main_tank = Tank_MainTank();
	TTank *last = main_tank->fPrev;

	self->fFreeHeapOnDestroy = in_free_heap_on_destroy;

	if (in_main_tank) {
		SLIM_ASSERT(self == main_tank);
		main_tank->fPrev = main_tank;
		main_tank->fNext = main_tank;
	} else {
		SLIM_ASSERT(self != main_tank);
		last->fNext = self;
		main_tank->fPrev = self;
		self->fNext = main_tank;
		self->fPrev = last;
	}

	SLIM_MEMORY_DEBUGNOTIFY(ATTACHTANK, 0, 0, 0, 0, 0, self, slim_nil);

	return slim_true;
}

static void
TTank_Detach(TTank *self)
{
	if (self == Tank_MainTank()) {
		SLIM_ASSERT(self->fPrev == self);
		SLIM_ASSERT(self->fNext == self);
		self->fPrev = slim_nil;
		self->fNext = slim_nil;
	} else {
		self->fPrev->fNext = self->fNext;
		self->fNext->fPrev = self->fPrev;
		self->fPrev = slim_nil;
		self->fNext = slim_nil;
	}
	
	SLIM_MEMORY_DEBUGNOTIFY(DETACHTANK, 0, 0, 0, 0, 0, self, slim_nil);
}

/*
 * Tank is detachable only if no block is allocated.
 * In this sense, the main tank is not detacable at any time.
 */
 
static slim_bool
TTank_IsDetachable(TTank *self)
{
	return self->fBlocks == self->fRemainingBlocks;
}

/*
 * Tank_MemoryToTank returns the tank
 * that contains the given address.
 * N.B. This function is slow.
 * Do not use in inner-loop.
 * We use the linear search algorithm
 * because we do not have space in memory
 * to keep the backlink to its tank.
 */

static TTank *
Tank_MemoryToTank(void *in_memory)
{
	TTank *main_tank = Tank_MainTank();
	TTank *tank = main_tank;

	do {
		SLIM_TANK_VERIFY_TANK(tank);
		if (tank->fHeapBase <= in_memory && in_memory < tank->fHeapBreak) {
			return tank;
		}
		tank = tank->fNext;
	} while (tank != main_tank);
	SLIM_TANK_VERIFY_TANK(slim_nil); /* intentional */
	return slim_nil;
}

/*
 * Tank_ExtendSubTank tries to allocate a new sub tank,
 * and attach it.
 * Given in_size can be smaller thank fMinSubTankBytes.
 * In that case, allocate size will be enlarged to fMinSubTankBytes,
 * Then it is passed to TankPeerAllocProc.
 * Just after Tank_ExtendSubTank return non-NULL value,
 * allocating in_size memory will always succeed.
 */

static TTank *
Tank_ExtendSubTank(slim_int in_size)
{
	TTankInfo *info = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankInfo);
	TTank *tank;
	slim_int size = in_size;

	/* auto extend? */
	if (!info->fAutoExtend) {
		/* No. */
		return slim_nil;
	}

	/* Increment size. */
	{
		/* (1) for alignment loss (fHeapBase and fHeapBreak) */
		size += SLIM_MEMORY_BSIZE * 2;
		/* (2) for TTank and extra space */
		size += SLIM_MEMORY_BSIZE;
		/* (3) for fHeapMap loss */
		{
			slim_int heap_blocks = size >> SLIM_MEMORY_BLOG;
			slim_int map_blocks = SLIM_ROUNDUP_P2((heap_blocks + 1) * sizeof(TMemBlock), SLIM_MEMORY_BSIZE) >> SLIM_MEMORY_BLOG;
			/* You must take fHeapMap itself into account for map_blocks. */
			map_blocks += SLIM_ROUNDUP_P2((map_blocks + 1) * sizeof(TMemBlock), SLIM_MEMORY_BSIZE) >> SLIM_MEMORY_BLOG;
			size += map_blocks * SLIM_MEMORY_BSIZE;
		}
	}

	/* Do not allocate in too small size. */
	if (size <= info->fMinSubTankBytes) {
		size = info->fMinSubTankBytes;
	}

	/* Create and attach a tank. */
	tank = Tank_CreateByLength(size);
	if (!tank) {
		/* SLIM_DP(("Tank_ExtendSubTank: fail to allocate a subtank.")); */
		return slim_nil;
	}
	
	SLIM_TANK_VERIFY_TANK(tank);
	return tank;
}

/*
 * Tank_InterTankCompact compacts movable blocks into the main tank.
 * The main tank has all pointers to movable blocks (master pointer).
 * We iterate in the structure and checks the area can be movable.
 * If the area is movable and if the main tank has enough memory,
 * move the are into the main tank.
 * After checking all blocks of all tanks, detach all detachable tanks.
 */

static void
Tank_InterTankCompact(void)
{
	slim_int i;
	TTank *main_tank = Tank_MainTank();
	TMasterPtrBlk *mptrblk;
	void **h; /* master pointer and tank */
	void *p; /* h[0] */
	TTank *t; /* h[1] */
	void *newp;
	TTank *tank;
	slim_int block;
	TMemBlock *mp;
	slim_int size;
	slim_word from;
	slim_bool *detachable_subtank_exist = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_DetachableSubTankExist);
	slim_int new_block;

	SLIM_ASSERT(main_tank);
	SLIM_TANK_VERIFY_ALL();
	
	/* Tank loop, tail first. */
	for (tank = main_tank->fPrev; tank != main_tank; tank = tank->fPrev) {
		SLIM_TANK_VERIFY_ASSERT(tank);
		/* Note that master pointer block will be scanned in many times (number of sub tanks) */
		mptrblk = main_tank->fMPtrBlk;
		for (;;) {
			for (i = 0, h = &mptrblk->fMasterPtrAndTank[i]; i < SLIM_MEMORY_MPTRS_PER_BLK; i += 2, h += 2) {
				p = h[0];
				t = h[1];
				if (!p) {
					/* This slot is empty. Try next slot. */
					continue;
				}
				if (t != tank) {
					/* Not interested in this tank now. Try next slot. */
					continue;
				}
				SLIM_TANK_VERIFY_ASSERT(t);
				block = TTank_A2B(t, p);
				mp = &t->fHeapMap[block];
				if (mp->uAllocBlock.fType > 0) {
					/* fragment */
					TMemFragSpec *mspec = (TMemFragSpec *)(((slim_byte *)*h) - SLIM_MEMORY_FRAGSPEC_SIZE);
					if (mspec->fLockCount > 0) {
						/* not movable */
						continue;
					}
					SLIM_ASSERT(mspec->fLockCount == 0);
					size = (1 << mp->uAllocBlock.fType);
				} else {
					/* allocated block */
					if (mp->uAllocBlock.fLockCount > 0) {
						/* not movable */
						continue;
					}
					SLIM_ASSERT(mp->uAllocBlock.fLockCount == 0);
					size = mp->uAllocBlock.fSize << SLIM_MEMORY_BLOG;
				}
				SLIM_ASSERT(size > 0);
				newp = TTank_alloc_block(main_tank, main_tank, size, SLIM_FLAG_NONE | SLIM_MEMORY_DONOT_COMPACTION, &new_block);
				if (!newp) {
					/* Not enough memory in main tank. */
					continue;
				}
				/* Newly allocated block is in the main tank. */
				SLIM_TANK_VERIFY_ASSERT(main_tank->fHeapBase <= newp);
				SLIM_TANK_VERIFY_ASSERT((slim_byte *)newp + size < (slim_byte *)main_tank->fHeapBreak);
				/* Copy the content. */
				slim_memmove(newp, p, size);
				/* TODO: Do not support protect debug here. */
				from = TTank_BLOCK_FROM(t, p); /* TODO: faster logic. */
				h[0] = newp;
				/* update master pointer */
				TTank_block_set_mptr(main_tank, newp, h, new_block);
				TTank_BLOCK_SET_FROM(main_tank, newp, from);
				TTank_free_block(t, p, SLIM_TANK_PURGE_INTERTANKCOMPACT, block);
				SLIM_MEMORY_DEBUGNOTIFY(MOVEBLOCK, p, newp, (slim_int)h, 0, 0, t, main_tank);
			}
			if (mptrblk->fNext < 0) {
				break;
			}
			mptrblk = TTank_B2A(main_tank, mptrblk->fNext);
		}
		SLIM_TANK_VERIFY_ASSERT(mptrblk->fNext == -1);
	}

	SLIM_TANK_VERIFY_ALL();

	/*
	 * Check if detachable subtanks exist or not.
	 */
	for (tank = main_tank->fNext; tank != main_tank; tank = tank->fNext) {
		SLIM_TANK_VERIFY_TANK(tank);
		if (tank->fFreeHeapOnDestroy) {
			if (tank->fBlocks == tank->fRemainingBlocks) {
				/* free size equals to the all blocks. */
				SLIM_ASSERT(tank->fBlocks == tank->fHeapMap[tank->fHeapMap[-1].uFree.fNext].uFree.fSize);
				/* free list contains only one item. */
				SLIM_ASSERT(tank->fHeapMap[-1].uFree.fNext == tank->fHeapMap[-1].uFree.fPrev);
				/* SLIM_DP(("Destroy a tank after inter tank compaction. (tank = %x)", tank)); */
				*detachable_subtank_exist = slim_true;
				break;
			}
		}
	}

	SLIM_TANK_VERIFY_ALL();
}

/*
 * Tank_DeCompactForMptrEntry makes room in the main tank for a mptr entry.
 * Returns slim_true on success.
 * It scans through the mptrblk for movable blocks
 * at the highest possible address.
 * After finding movable blocks, it moves the blocks into in subtank.
 * If no room exists in all subtanks, a new subtank will be extended.
 */

static slim_bool
Tank_DeCompactForMptrEntry(TTank *main_tank)
{
	TMasterPtrBlk *mptr_blk[1024]; /* ugh!; config */
	TMasterPtrBlk *mptrblk;
	void *newp = slim_nil;
	TTank *tank;
	slim_int block;
	TMemBlock *mp;
	slim_int size;
	slim_word from;
	/* move_... is for moving block */
	void *move_p = slim_nil;
	slim_int move_size = 0;
	void **move_h = slim_nil;
	TTank *move_t = slim_nil;
	/* used in master pointer block scan loop */
	slim_int i;
	void **h = slim_nil; /* master pointer and tank */
	void *p; /* h[0] */
	TTank *t; /* h[1] */
	slim_int blk_index = 0;
	slim_int move_block = 0;
	slim_int new_block = 0;
	slim_bool fin_subtank;

	SLIM_ASSERT(main_tank);
	SLIM_TANK_VERIFY_ALL();

	/* master pointer block scan loop */
	mptrblk = main_tank->fMPtrBlk;
retry:
	mptr_blk[0] = 0;
	mptr_blk[SLIM_ARRAYSIZE(mptr_blk) - 1] = mptrblk;
	for (i = SLIM_ARRAYSIZE(mptr_blk) - 2; i >= 0; i--) {
		mptrblk = TTank_B2A(main_tank, mptrblk->fNext);
		if (mptrblk->fNext < 0) {
			break;
		}
		mptr_blk[i] = mptrblk;
	}
	for (blk_index = i + 1, fin_subtank = slim_false; blk_index < SLIM_ARRAYSIZE(mptr_blk); blk_index++) {
		mptrblk = mptr_blk[blk_index];
		i = SLIM_MEMORY_MPTRS_PER_BLK;
		if (i & 0x00000001) {
			i -= 1;
		} else {
			i -= 2;
		}
		for (h = &mptrblk->fMasterPtrAndTank[i]; i > 0; i -= 2, h -= 2)
		{
			p = h[0];
			t = h[1];
			if (!p) {
				/* This slot is empty. Try next slot. */
				continue;
			}
			if (t != main_tank) {
				/*
				 * Not interested in this slot.
				 * This memory is already not in the main tank.
				 * Try next slot.
				 */
				continue;
			}
			SLIM_TANK_VERIFY_ASSERT(t);
			block = TTank_A2B(t, p);
			mp = &t->fHeapMap[block];
			if (mp->uAllocBlock.fType > 0) {
				/*
				 * fragment.
				 * fragment is not good for decompaction for a mptr entry.
				 * Try next slot.
				 */
				continue;
			}
			/* allocated block */
			SLIM_ASSERT(mp->uAllocBlock.fType == 0);
			if (mp->uAllocBlock.fLockCount > 0) {
				/* not movable, Try next slot. */
				continue;
			}
			SLIM_ASSERT(mp->uAllocBlock.fLockCount == 0);
			size = mp->uAllocBlock.fSize << SLIM_MEMORY_BLOG;
			SLIM_ASSERT(size > 0);
			/* Movable block (block, size, mp) is found. */
			/*
			 * Address comparison.
			 * Block at higher address is prefereble.
			 * Because master pointer block is used in long-term.
			 */
			if (move_p < p) {
				/* SLIM_DP(("Tank_DeCompactForMptrEntry: p = 0x%08X", p)); */
				move_p = p;
				move_size = size;
				move_h = h;
				move_t = t;
				move_block = block;
				goto head_first;
			}
		try_subtank_again:
			;
		}
	}
	SLIM_TANK_VERIFY_ASSERT(mptrblk->fNext == -1);
	if (mptr_blk[0] && mptr_blk[0]->fNext >= 0) {
		mptrblk = TTank_B2A(main_tank, mptr_blk[0]->fNext);
		goto retry;
	}
	fin_subtank = slim_true;
	/* No movable block? */
	if (!move_p) {
		SLIM_DP(("Tank_DeCompactForMptrEntry: no movable blocks in the main tank."));
		goto error_exit;
	}

	/* move_... is the movable block. */
	SLIM_ASSERT(move_size >= SLIM_MEMORY_BSIZE);
	SLIM_ASSERT(move_p != slim_nil);
	SLIM_ASSERT(move_h != slim_nil);
	SLIM_ASSERT(move_t == main_tank);
	SLIM_ASSERT(move_h[0] == move_p);
	SLIM_ASSERT(move_h[1] == move_t);

	/* Tank loop, head first. */
head_first:
	for (tank = main_tank->fNext; tank != main_tank; tank = tank->fNext) {
		SLIM_TANK_VERIFY_ASSERT(tank);
		newp = TTank_alloc_block(tank, main_tank, move_size, SLIM_FLAG_NONE | SLIM_MEMORY_DONOT_COMPACTION, &new_block);
		if (newp) {
			goto new_block_allocated;
		}
		if (!fin_subtank) {
			goto try_subtank_again;
		}
		/* Not enough memory in the subtank. Try next subtank. */
	}

	/*
	 * Try extending a new subtank.
	 */
	tank = Tank_ExtendSubTank(move_size);
	if (!tank) {
		SLIM_DP(("Tank_DeCompactForMptrEntry: cannot extend a subtank."));
		goto error_exit;
	}
	newp = TTank_alloc_block(tank, main_tank, move_size, SLIM_FLAG_NONE | SLIM_MEMORY_DONOT_COMPACTION, &new_block);
	if (!newp) {
		SLIM_DP(("Tank_DeCompactForMptrEntry: cannot extend an enough subtank."));
		goto error_exit;
	}

new_block_allocated:
	SLIM_ASSERT(newp);
	/* Newly allocated block is in the subtank. */
	SLIM_TANK_VERIFY_ASSERT(tank->fHeapBase <= newp);
	SLIM_TANK_VERIFY_ASSERT((slim_byte *)newp + size < (slim_byte *)tank->fHeapBreak);
	SLIM_TANK_VERIFY_ASSERT(tank != main_tank);
	/* Copy the content. */
	slim_memmove(newp, move_p, move_size);
	/* TODO: Do not support protect debug here. */
	from = TTank_BLOCK_FROM(move_t, move_p); /* TODO: faster logic. */
	move_h[0] = newp;
	/* update master pointer */
	TTank_block_set_mptr(tank, newp, move_h, new_block);
	TTank_BLOCK_SET_FROM(tank, newp, from);
	TTank_free_block(move_t, move_p, SLIM_TANK_PURGE_DECOMPACT_FOR_MPTRENTRY, move_block);
	SLIM_MEMORY_DEBUGNOTIFY(MOVEBLOCK, move_p, newp, (slim_int)move_h, 0, 0, move_t, tank);
	/* Done. Now the main tank has room (at least) one block. */
	SLIM_DP(("Tank_DeCompactForMptrEntry: OK."));
	SLIM_TANK_VERIFY_ALL();
	return slim_true;

error_exit:
	SLIM_DP(("slim_handle exhausted."));
	SLIM_TANK_VERIFY_ALL();
	return slim_false;
}

/*
 * Tank_DetachAllDetachableSubTanks detaches all detachable tanks.
 * This is called at the safe position after InterTankCompaction.
 * 'Safe position' means that no functions hold
 * the pointer of being detached tanks.
 * Tank_DetachAllDetachableSubTanks does not detach the main tank.
 */

static void
Tank_DetachAllDetachableSubTanks(TTank *main_tank)
{
	TTank *tank;
	slim_bool *detachable_subtank_exist = &SLIM_RESOLVE_GLOBAL_VAR(gSlim_DetachableSubTankExist);

	SLIM_TANK_VERIFY_ALL();
	if (!*detachable_subtank_exist) {
		/* no detachable subtanks */
		return;
	}

again:
	tank = main_tank->fPrev; /* from the tail. */
	SLIM_TANK_VERIFY_TANK(tank);
	while (tank != main_tank) {
		/* detachable? */
		/*
		 * Explicitly attached by user MUST be fFreeHeapOnDestroy == slim_false.
		 * cf. slim_tank_attach
		 */
		if (tank->fFreeHeapOnDestroy) {
			if (tank->fBlocks == tank->fRemainingBlocks) {
				/* free size equals to the all blocks. */
				SLIM_ASSERT(tank->fBlocks == tank->fHeapMap[tank->fHeapMap[-1].uFree.fNext].uFree.fSize);
				/* free list contains only one item. */
				SLIM_ASSERT(tank->fHeapMap[-1].uFree.fNext == tank->fHeapMap[-1].uFree.fPrev);
				/* SLIM_DP(("Destroy a tank after inter tank compaction. (tank = %x)", tank)); */
				Tank_Destroy(tank);
				/* As tank is destroyed, you continue loop from the beginning. */
				SLIM_TANK_VERIFY_ALL();
				goto again;
			}
		}
		tank = tank->fPrev;
		SLIM_TANK_VERIFY_TANK(tank);
	}

	/* No more detachable subtanks */
	*detachable_subtank_exist = slim_false;
	
	SLIM_TANK_VERIFY_ALL();
}

static slim_bool
TTank_IsLocked(TTank *self, void *in_addr, slim_int block)
{
	TMemBlock *mp = &self->fHeapMap[block];
	slim_int type = mp->uAllocBlock.fType;
	
	SLIM_TANK_VERIFY_MEMBLOCK(self, mp);
	if (type == 0) {
		if (mp->uAllocBlock.fLockCount > 0) {
			return slim_true;
		}
	} else {
		TMemFragSpec *mspec = (TMemFragSpec *)((slim_byte *)in_addr - SLIM_MEMORY_FRAGSPEC_SIZE);
		SLIM_ASSERT(type > 0);
		if (mspec->fLockCount > 0){
			return slim_true;
		}
	}
	return slim_false;
}

/* TODO: Use two tank arguments for realloc */
#ifdef SLIM_TANK_NOTIFY
static void
slim_tank_memory_debug_notify(slim_int in_code, void *in_addr1, void *in_addr2, slim_int in_sz1, slim_int in_sz2, slim_word in_from, void *in_tank1, void *in_tank2)
{
	slim_bool enable_allocfree = slim_false;
	slim_bool enable_lockcount = slim_false;
	slim_bool enable_locatecount = slim_false;

	switch (in_code){
	case SLIM_MEMORY_DEBUGNOTIFY_INITHEAP:
		SLIM_DP(("Tank:notify:INITHEAP:%08x:%08x:%d:%d", in_addr1, in_addr2, in_sz1, in_sz2));
		break;

	case SLIM_MEMORY_DEBUGNOTIFY_ALLOCMPTRBLK:
		if(enable_allocfree) {
			SLIM_DP(("Tank:notify:ALLOCMPTRBLK:%08x:%d", in_addr1, in_sz1));
		}
		break;
	case SLIM_MEMORY_DEBUGNOTIFY_FREEMPTRBLK:
		if(enable_allocfree) {
			SLIM_DP(("Tank:notify:FREEMPTRBLK:%08x", in_addr1));
		}
		break;
	case SLIM_MEMORY_DEBUGNOTIFY_ALLOCMEMORY:
		if(enable_allocfree) {
			SLIM_DP(("Tank:notify:ALLOCMEMORY:%08x:%d:%d:%d", in_addr2, in_sz1, in_sz2, in_from));
		}
		break;
	case SLIM_MEMORY_DEBUGNOTIFY_FREEMEMORY:
		if(enable_allocfree) {
			SLIM_DP(("Tank:notify:FREEMEMORY:%08x", in_addr2));
		}
		break;
	case SLIM_MEMORY_DEBUGNOTIFY_REALLOCMEMORY:
		if(enable_allocfree) {
			SLIM_DP(("Tank:notify:REALLOCMEMORY:%08x:%08x:%d:%d", in_addr1, in_addr2, in_sz1, in_sz2));
		}
		break;
	case SLIM_MEMORY_DEBUGNOTIFY_ALLOCHANDLE:
		if(enable_allocfree) {
			SLIM_DP(("Tank:notify:ALLOCHANDLE:%08x:%08x:%d:%d:%d", in_addr1, in_addr2, in_sz1, in_sz2, in_from));
		}
		break;
	case SLIM_MEMORY_DEBUGNOTIFY_FREEHANDLE:
		if(enable_allocfree) {
			SLIM_DP(("Tank:notify:FREEHANDLE:%08x:%08x", in_addr1, in_addr2));
		}
		break;
	case SLIM_MEMORY_DEBUGNOTIFY_ALLOCVHANDLE:
		if(enable_allocfree) {
			SLIM_DP(("Tank:notify:ALLOCVHANDLE:%08x:%08x:%d:%d:%d:%08x:%08x", in_addr1, in_addr2, in_sz1, in_sz2, in_from, in_tank1, in_tank2));
		}
		break;
	case SLIM_MEMORY_DEBUGNOTIFY_FREEVHANDLE:
		if(enable_allocfree) {
			SLIM_DP(("Tank:notify:FREEVHANDLE:%08x:%08x:%08x", in_addr1, in_addr2, in_tank1));
		}
		break;
	case SLIM_MEMORY_DEBUGNOTIFY_REALLOCVHANDLE:
		if(enable_allocfree) {
			SLIM_DP(("Tank:notify:REALLOCVHANDLE:%08x:%08x:%d:%d:%08x:%08x", in_addr1, in_addr2, in_sz1, in_sz2, in_tank1, in_tank2));
		}
		break;
	case SLIM_MEMORY_DEBUGNOTIFY_MOVEBLOCK:
		if(enable_allocfree) {
			SLIM_DP(("Tank:notify:MOVEBLOCK:%08x:%08x:%d", in_addr1, in_addr2, in_sz1));
		}
		break;

	case SLIM_MEMORY_DEBUGNOTIFY_LOCKHANDLE:
		if(enable_lockcount) {
			SLIM_DP(("Tank:notify:LOCKHANDLE:%08x:%08x:%d", in_addr1, in_addr2, in_sz1));
		}
		break;
	case SLIM_MEMORY_DEBUGNOTIFY_LOCATEHANDLE:
		if(enable_locatecount) {
			SLIM_DP(("Tank:notify:LOCATEHANDLE:%08x:%08x:%d", in_addr1, in_addr2, in_sz1));
		}
		break;
	case SLIM_MEMORY_DEBUGNOTIFY_LOCKVHANDLE:
		if(enable_lockcount) {
			SLIM_DP(("Tank:notify:LOCKVHANDLE:%08x:%08x:%d", in_addr1, in_addr2, in_sz1));
		}
		break;
	case SLIM_MEMORY_DEBUGNOTIFY_LOCATEVHANDLE:
		if(enable_locatecount) {
			SLIM_DP(("Tank:notify:LOCATEVHANDLE:%08x:%08x:%d", in_addr1, in_addr2, in_sz1));
		}
		break;

	case SLIM_MEMORY_DEBUGNOTIFY_FINALIZE:
		SLIM_DP(("Tank:notify:FINALIZE:%08x", in_addr1));
		break;

	case SLIM_MEMORY_DEBUGNOTIFY_CREATETANK:
		SLIM_DP(("Tank:notify:CREATETANK:%08x", in_tank1));
		break;

	case SLIM_MEMORY_DEBUGNOTIFY_DESTROYTANK:
		SLIM_DP(("Tank:notify:DESTROYTANK:%08x", in_tank1));
		break;

	case SLIM_MEMORY_DEBUGNOTIFY_ATTACHTANK:
		SLIM_DP(("Tank:notify:ATTACHTANK:%08x", in_tank1));
		break;

	case SLIM_MEMORY_DEBUGNOTIFY_DETACHTANK:
		SLIM_DP(("Tank:notify:DETACHTANK:%08x", in_tank1));
		break;
	}
}
#endif /* define(SLIM_TANK_NOTIFY) */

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
#endif

void *
sii_peer_memory_alloc(sii_opaque in_context, sii_int in_size)
{
	void *p;
	TTank *main_tank = Tank_MainTank();
	TTank *tank = main_tank;
	slim_bool extended = slim_false;
	slim_int block;
	
	SLIM_ENTER(sii_peer_memory_alloc);
	
	slim_tank_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;

#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
#endif

retry:
	/* Allocate a block in the tank. */
	SLIM_TANK_VERIFY_TANK(tank);
	p = TTank_alloc_block(tank, main_tank, in_size, SLIM_CONFIG_SIIMEMORY_POLICY, &block);
	if (p == slim_nil) {
		SLIM_MEMORY_DEBUGNOTIFY(ALLOCSIIMEMORY, slim_nil, p, in_size, 0, 0, slim_nil, slim_nil);

		/* Try next tank. */
		if (!extended) {
			tank = tank->fNext;
			if (tank != main_tank) {
				SLIM_TANK_VERIFY_TANK(tank);
				goto retry;
			}
		}

		/* Try to extend. */
		if (!extended) {
			extended = slim_true;
			tank = Tank_ExtendSubTank(in_size);
			if (tank) {
				SLIM_TANK_VERIFY_TANK(tank);
				goto retry;
			}
		}

		/* Try to recover. */
		if (slim_tank_memory_invoke_new_handler(in_size)) {
			tank = main_tank;
			goto retry;
		}

		/* No way. */
		SLIM_ASSERT(extended);
		goto error_exit;
	}

	TTank_lock_block(tank, p, 1, block);
	SLIM_MEMORY_CHECK_OVERWRITE_WRITE(p);
	TTank_BLOCK_SET_FROM(tank, p, SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom));
	SLIM_MEMORY_DEBUGNOTIFY(ALLOCSIIMEMORY, slim_nil, p, in_size, TTank_block_size(tank, p, block), TTank_debug_from(tank, p), slim_nil, slim_nil);

	Tank_DetachAllDetachableSubTanks(main_tank);
	slim_tank_memory_mutex_unlock();
#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	p = (slim_byte *)p + SLIM_MEMORY_CHECKOW_BYTES;
#endif
	SII_MEMORY_PEER_DP(("[%dA> sz=%d, %08p", SLIM_RESOLVE_GLOBAL_VAR(gSlim_SIIAllocCount)++, in_size, p));
	return p;

error_exit:
	Tank_DetachAllDetachableSubTanks(main_tank);
	slim_tank_memory_mutex_unlock();
	SII_MEMORY_PEER_DP(("[%dA> sz=%d (failed)", SLIM_RESOLVE_GLOBAL_VAR(gSlim_SIIAllocCount)++, in_size));
	return sii_nil;
}

void *
sii_peer_memory_realloc(sii_opaque in_context, void *in_p, sii_int in_size)
{
	void *in_memory = in_p;
	void *p;
	TTank *tank;
	TTank *org_tank;
	TTank *main_tank = Tank_MainTank();
	slim_int org_size;
	slim_bool is_compact = slim_false;
	slim_int org_block, new_block;
	SLIM_TANK_ON_MEMORY_DEBUG(slim_word from);
	
	SLIM_ENTER(sii_peer_memory_realloc);

	/* Outside critical section */
	if (!in_memory) {
		SII_MEMORY_PEER_DP(("[%dR> sii realloc (size=%d): given pointer was nil, delegate to alloc.", SLIM_RESOLVE_GLOBAL_VAR(gSlim_SIIReallocCount)++, in_size));
		return sii_peer_memory_alloc(in_context, in_size);
	}

	slim_tank_memory_mutex_lock();
	SLIM_MEMORY_CHECKLOCATE;

	org_tank = tank = Tank_MemoryToTank(in_memory);
	SLIM_ASSERT(tank);
	if (!tank) {
		/* Invalid pointer, I cannot treat this properly. */
		goto error_exit;
	}

#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	in_size += SLIM_MEMORY_CHECKOW_BYTES * 2;
	in_memory = (slim_byte *)in_memory - SLIM_MEMORY_CHECKOW_BYTES;
	SLIM_MEMORY_CHECK_OVERWRITE_CHECK(in_memory);
#endif

	org_block = TTank_A2B(org_tank, in_memory);
	org_size = TTank_block_size(org_tank, in_memory, org_block);
	SLIM_TANK_ON_MEMORY_DEBUG(from = TTank_BLOCK_FROM(org_tank, in_memory));

retry:
	TTank_lock_block(org_tank, in_memory, -1, org_block);
	p = TTank_realloc_block(org_tank, main_tank, in_memory, in_size, SLIM_CONFIG_SIIMEMORY_POLICY, org_block, &new_block);
	if (!p) {
		TTank_lock_block(org_tank, in_memory, 1, org_block);
		SLIM_ASSERT(org_size <= in_size);
		SLIM_MEMORY_DEBUGNOTIFY(REALLOCSIIMEMORY, in_memory, p, in_size, 0, 0, slim_nil, slim_nil);

		/* Try to compact. */
		if (!is_compact) {
			/*
			 * Compact memory outside of TTank_realloc_block.
			 * Because TTank_realloc_block() inhibits compaction.
			 */
			is_compact = slim_true;
			Tank_CompactAllTanks(main_tank);
			goto retry;
		}

		/* Try to InterTankRealloc. */
		tank = main_tank;
		do {
			SLIM_TANK_VERIFY_TANK(tank);
			p = TTank_alloc_block(tank, main_tank, in_size, SLIM_CONFIG_SIIMEMORY_POLICY, &new_block);
			if (p) {
				slim_memmove(p, in_memory, org_size);
				TTank_lock_block(org_tank, in_memory, -1, org_block);
				TTank_free_block(org_tank, in_memory, SLIM_TANK_PURGE_MEM_REALLOC_INTERTANK, org_block);
				goto allocated;
			}
			tank = tank->fNext;
		} while (tank != main_tank);

		/* Try to extend. */
		tank = Tank_ExtendSubTank(in_size);
		if (tank) {
			SLIM_TANK_VERIFY_TANK(tank);
			p = TTank_alloc_block(tank, main_tank, in_size, SLIM_CONFIG_SIIMEMORY_POLICY, &new_block);
			SLIM_ASSERT(p);
			if (p) {
				slim_memmove(p, in_memory, org_size);
				TTank_lock_block(org_tank, in_memory, -1, org_block);
				TTank_free_block(org_tank, in_memory, SLIM_TANK_PURGE_MEM_REALLOC_EXTEND, org_block);
				goto allocated;
			}
			Tank_Destroy(tank);
			tank = slim_nil;
		}

		/* Try to recover. */
		if (slim_tank_memory_invoke_new_handler(in_size)) {
			tank = org_tank;
			goto retry;
		}

		/* No way. */
		goto error_exit;
	}

allocated:
	TTank_lock_block(tank, p, 1, new_block);
	SLIM_MEMORY_CHECK_OVERWRITE_WRITE(p);
	SLIM_MEMORY_DEBUGNOTIFY(REALLOCSIIMEMORY, in_memory, p, in_size, TTank_block_size(tank, p, new_block), 0, org_tank, tank);
	TTank_BLOCK_SET_FROM(tank, p, from);
	Tank_DetachAllDetachableSubTanks(main_tank);
	slim_tank_memory_mutex_unlock();
#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	p = (slim_byte *)p + SLIM_MEMORY_CHECKOW_BYTES;
#endif
	SII_MEMORY_PEER_DP(("[%dR> sz=%d, %08p -> %08p", SLIM_RESOLVE_GLOBAL_VAR(gSlim_SIIReallocCount)++, in_size, in_p, p));
	return p;

error_exit:
	Tank_DetachAllDetachableSubTanks(main_tank);
	slim_tank_memory_mutex_unlock();
	SII_MEMORY_PEER_DP(("[%dR> sz=%d, %08p (failed)", SLIM_RESOLVE_GLOBAL_VAR(gSlim_SIIReallocCount)++, in_size, in_p));
	return sii_nil;
}

void
sii_peer_memory_free(sii_opaque in_context, void *in_p)
{
	TTank *tank;
	slim_int b;
    /* Do not call with NULL. Because it does nothing and such how to use causes confusion. */
    SLIM_ASSERT(in_p);

	SLIM_ENTER(sii_peer_memory_free);

	slim_tank_memory_mutex_lock();
#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
	in_p = (slim_byte *)in_p - SLIM_MEMORY_CHECKOW_BYTES;
#endif
	SLIM_MEMORY_CHECK_OVERWRITE_CHECK(in_p);

	tank = Tank_MemoryToTank(in_p);
	SLIM_MEMORY_DEBUGNOTIFY(FREESIIMEMORY, slim_nil, in_p, 0, 0, 0, slim_nil, slim_nil);
	b = TTank_A2B(tank, in_p);
	TTank_lock_block(tank, in_p, -1, b);
	TTank_free_block(tank, in_p, 0, b);
	slim_tank_memory_mutex_unlock();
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
#endif
#endif /* end SLIM_CONFIG_LOOM && SII_CONFIG_USE_SLIMMEMORY */

#endif /* defined(SLIM_CONFIG_MOD_MEMORY) */
