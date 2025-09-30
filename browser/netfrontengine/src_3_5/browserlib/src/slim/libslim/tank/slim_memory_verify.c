/*
	slim_memory_verify.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/private/tank/mem_rslv.h>

#ifdef SLIM_CONFIG_MOD_MEMORY

#ifdef SLIM_TANK_VERIFY

/* SLIM_TANK_VERIFY_HARD enables very hard (and slow) verification. */
/* #define SLIM_TANK_VERIFY_HARD */

/* Utility macros */
#define SLIM_TANK_VERIFY_ASSERT_RETURN(expr) do { if (!(expr)) { SLIM_TANK_VERIFY_PRINT(expr); return slim_false; } } while (0)
#define SLIM_TANK_VERIFY_BLOCKNUMBER_RETURN(heap_blocks, b) SLIM_TANK_VERIFY_ASSERT_RETURN(-1 <= (b)); SLIM_TANK_VERIFY_ASSERT_RETURN((b) < (heap_blocks))

void
Tank_VerifyPrint(slim_char *in_s)
{
	SLIM_DP(("Verify ERROR: %s", in_s));
	SLIM_MEMORY_DEBUGNOTIFY_ALERT(in_s);
}

slim_bool
TTank_VerifyTankShallow(TTank *self)
{
	TTank *main_tank = Tank_MainTank();
	TTank *tank = main_tank;
	do {
		if (tank == self) {
			return slim_true;
		} else if (tank == slim_nil) {
			SLIM_DP(("TTank_VerifyTankShallow: self = %08X", self));
			Tank_VerifyPrint(SLIM_T("self is not a TTank (and tank ring is broken)."));
			return slim_false;
		}
		tank = tank->fNext;
	} while (tank != main_tank);
	SLIM_DP(("TTank_VerifyTankShallow: self = %08X", self));
	Tank_VerifyPrint(SLIM_T("self is not a TTank."));
	return slim_false;
}

slim_bool
Tank_VerifyHandleShallow(slim_handle in_handle)
{
	void *p = (void *)in_handle;
	TTank *main_tank = Tank_MainTank();
	TMasterPtrBlk *mptrblk = main_tank->fMPtrBlk;
	
	if (!in_handle) {
		Tank_VerifyPrint(SLIM_T("Tank_VerifyHandleShallow: in_handle is slim_nil."));
		return slim_false;
	}
	while (mptrblk) {
		if ((void *)mptrblk->fMasterPtrAndTank <= p && p < (void *)(((slim_byte *)mptrblk) + SLIM_MEMORY_BSIZE)) {
			break;
		} else if (mptrblk->fNext < 0) {
			Tank_VerifyPrint(SLIM_T("Tank_VerifyHandleShallow: in_handle is not valid."));
			return slim_false;
		}
		mptrblk = TTank_B2A(main_tank, mptrblk->fNext);
	}
	return slim_true;
}

slim_bool
TTank_VerifyMPtrBlk(TTank *self)
{
	slim_int i;
	TMasterPtrBlk *mptrblk = self->fMPtrBlk;
	void **p;

	if (mptrblk) {
		SLIM_TANK_VERIFY_ASSERT_RETURN(self == Tank_MainTank());
		SLIM_TANK_VERIFY_ASSERT_RETURN(mptrblk);
		for (;;) {
			/* mptrblk->fNext */
			SLIM_TANK_VERIFY_ASSERT_RETURN(mptrblk->fFree >= 0);
			for (i = 0, p = &mptrblk->fMasterPtrAndTank[i]; i < SLIM_MEMORY_MPTRS_PER_BLK; i += 2, p += 2) {
				SLIM_TANK_VERIFY_ASSERT_RETURN(!p[0] || (p[0] && p[1]));
				SLIM_TANK_VERIFY_ASSERT_RETURN((p[1] == slim_nil) || TTank_VerifyTankShallow((TTank *)p[1]));
			}
			if (mptrblk->fNext < 0) {
				break;
			} else {
				mptrblk = TTank_B2A(self, mptrblk->fNext);
			}
		}
	} else {
		SLIM_TANK_VERIFY_ASSERT_RETURN(self != Tank_MainTank());
	}
	return slim_true;
}

slim_bool
TTank_VerifyMemBlock(TTank *self, TMemBlock *in_mp)
{
	TMemBlock *tail_mp = slim_nil;
	slim_int type = in_mp->uAllocBlock.fType;
	
	if (type == 0) {
		/* TMemBlock_AllocBlock */
		SLIM_TANK_VERIFY_ASSERT_RETURN(in_mp->uAllocBlock.fSize > 0);
		SLIM_TANK_VERIFY_ASSERT_RETURN(in_mp->uAllocBlock.fLockCount >= 0);
		SLIM_TANK_VERIFY_ASSERT_RETURN(in_mp->uAllocBlock.fFrom >= 0);
		if (in_mp == &self->fHeapMap[0]) {
			/* in_mp is for the first block (map_blocks) */
			/* Do not check tail_mp, but check block size. */
			slim_byte *p = self->fHeapBase;
			slim_byte *q = self->fHeapBreak;
			slim_int heap_blocks = (q - p) >> SLIM_MEMORY_BLOG;
			slim_int map_blocks = SLIM_ROUNDUP_P2((heap_blocks + 1) * sizeof(TMemBlock), SLIM_MEMORY_BSIZE) >> SLIM_MEMORY_BLOG;
			SLIM_TANK_VERIFY_ASSERT_RETURN(p < q);
			SLIM_TANK_VERIFY_ASSERT_RETURN(in_mp->uAllocBlock.fSize == map_blocks);
		} else {
			tail_mp = in_mp + in_mp->uAllocBlock.fSize - 1;
			/* tail check */
			SLIM_TANK_VERIFY_ASSERT_RETURN(tail_mp->uAllocBlock.fType == 0);
			SLIM_TANK_VERIFY_ASSERT_RETURN(tail_mp->uAllocBlock.fSize == in_mp->uAllocBlock.fSize);
		}
	} else if (type > 0) {
		/* TMemBlock_AllocFrag */
		SLIM_TANK_VERIFY_ASSERT_RETURN(in_mp->uAllocFrag.fType > 0);
		SLIM_TANK_VERIFY_ASSERT_RETURN(in_mp->uAllocFrag.fType < SLIM_MEMORY_BLOG);
		SLIM_TANK_VERIFY_ASSERT_RETURN(in_mp->uAllocFrag.fFree <= (SLIM_MEMORY_BSIZE >> type));
		SLIM_TANK_VERIFY_ASSERT_RETURN(in_mp->uAllocFrag.fToBeSplit >= -1);
		SLIM_TANK_VERIFY_ASSERT_RETURN(in_mp->uAllocFrag.fToBeSplit < SLIM_MEMORY_BSIZE);
		SLIM_TANK_VERIFY_ASSERT_RETURN(in_mp->uAllocFrag.fFreeList >= -1);
		SLIM_TANK_VERIFY_ASSERT_RETURN(in_mp->uAllocFrag.fFreeList < SLIM_MEMORY_BSIZE);
		SLIM_TANK_VERIFY_ASSERT_RETURN((in_mp->uAllocFrag.fFreeList & ((1 << type) - 1)) == 0 || in_mp->uAllocFrag.fFreeList == -1);
		SLIM_TANK_VERIFY_ASSERT_RETURN(in_mp->uAllocFrag.fNext >= -1);
		if (!TTank_VerifyBlockNumber(self, in_mp->uAllocFrag.fNext)) {
			Tank_VerifyPrint(SLIM_T("TTank_VerifyMemBlock: in_mp->uAllocFrag.fNext is not valid block number."));
			return slim_false;
		}
	} else {
		/* TMemBlock_Free */
		SLIM_TANK_VERIFY_ASSERT_RETURN(in_mp->uFree.fType == -1);
		SLIM_TANK_VERIFY_ASSERT_RETURN(in_mp->uFree.fSize > 0);
		SLIM_TANK_VERIFY_ASSERT_RETURN(in_mp->uFree.fNext >= -1);
		SLIM_TANK_VERIFY_ASSERT_RETURN(in_mp->uFree.fPrev >= -1);
	}
	return slim_true;
}

slim_bool
TTank_VerifyHeapMap(TTank *self)
{
	slim_byte *p;
	slim_byte *q;
	slim_int heap_blocks;
	slim_int block;
	
	SLIM_TANK_VERIFY_ASSERT_RETURN(self->fHeapMap);
	SLIM_TANK_VERIFY_ASSERT_RETURN(self->fHeapBase < (void *)self->fHeapMap);
	SLIM_TANK_VERIFY_ASSERT_RETURN((void *)self->fHeapMap < self->fHeapBreak);

	/* Get heap_blocks */
	p = self->fHeapBase;
	q = self->fHeapBreak;
	heap_blocks = (q - p) >> SLIM_MEMORY_BLOG;

	SLIM_TANK_VERIFY_ASSERT_RETURN(self->fHeapMap[-1].uFree.fType == -1);
	SLIM_TANK_VERIFY_ASSERT_RETURN(self->fHeapMap[-1].uFree.fSize == 0);
	if (!TTank_VerifyBlockNumber(self, self->fHeapMap[-1].uFree.fNext)) {
		Tank_VerifyPrint(SLIM_T("TTank_VerifyHeapMap: self->fHeapMap[-1].uFree.fNext is not valid block number."));
		return slim_false;
	}
	if (!TTank_VerifyBlockNumber(self, self->fHeapMap[-1].uFree.fPrev)) {
		Tank_VerifyPrint(SLIM_T("TTank_VerifyHeapMap: self->fHeapMap[-1].uFree.fPrev is not valid block number."));
		return slim_false;
	}

	/* Verify free list. */
	block = self->fHeapMap[-1].uFree.fNext;
	while (block != -1) {
		TMemBlock *mp = &self->fHeapMap[block];
		if (!TTank_VerifyBlockNumber(self, block)) {
			Tank_VerifyPrint(SLIM_T("TTank_VerifyHeapMap: block is not valid block number."));
			return slim_false;
		}
		SLIM_TANK_VERIFY_ASSERT_RETURN(mp->uFree.fType == -1);
		SLIM_TANK_VERIFY_ASSERT_RETURN(mp->uFree.fSize > 0);
		SLIM_TANK_VERIFY_ASSERT_RETURN(mp->uFree.fCompactHint >= 0);
		SLIM_TANK_VERIFY_ASSERT_RETURN(self->fHeapMap[mp->uFree.fPrev].uFree.fNext == block);
		SLIM_TANK_VERIFY_ASSERT_RETURN(self->fHeapMap[mp->uFree.fNext].uFree.fPrev == block);
		block = mp->uFree.fNext;
	}

	/* TODO: Verify alloc block. */
	/* TODO: Verify alloc frag. */

	return slim_true;
}

slim_bool
TTank_Verify(TTank *self)
{
	/* self is not nil. */
	if (!self) {
		SLIM_DP(("TTank_Verify: self is slim_nil."));
		return slim_false;
	}

	/* Shallow check. */
	if (!TTank_VerifyTankShallow(self)) {
		SLIM_DP(("TTank_Verify: self is not a TTank."));
		return slim_false;
	}

	/* fPrev */
	if (!(self->fPrev && self->fPrev->fNext && self->fPrev->fNext == self)) {
		SLIM_DP(("TTank_Verify: fPrev fNext mismatch."));
		return slim_false;
	}

	/* fNext */
	if (!(self->fNext && self->fNext->fPrev && self->fNext->fPrev == self)) {
		SLIM_DP(("TTank_Verify: fNext fPrev mismatch."));
		return slim_false;
	}
	SLIM_TANK_VERIFY_ASSERT_RETURN(self->fHeapBase);
	SLIM_TANK_VERIFY_ASSERT_RETURN(!(((slim_int)self->fHeapBase) & (SLIM_MEMORY_BSIZE-1)));
	SLIM_TANK_VERIFY_ASSERT_RETURN(self->fHeapBreak);
	SLIM_TANK_VERIFY_ASSERT_RETURN(!(((slim_int)self->fHeapBreak) & (SLIM_MEMORY_BSIZE-1)));
	SLIM_TANK_VERIFY_ASSERT_RETURN(self->fHeapBase < self->fHeapBreak);
	SLIM_TANK_VERIFY_ASSERT_RETURN(self->fTankAreaBytes > 0);
	SLIM_TANK_VERIFY_ASSERT_RETURN(self->fHeapNonAlignedAddress <= self->fHeapBase);
	SLIM_TANK_VERIFY_ASSERT_RETURN(self->fFreeHeapOnDestroy == slim_true || self->fFreeHeapOnDestroy == slim_false);

	/* fHeapMap */
	if (!TTank_VerifyHeapMap(self)) {
		return slim_false;
	}

	/* fFragBlk[SLIM_MEMORY_BLOG] */

	/* fCurFragBlk[SLIM_MEMORY_BLOG] */

	/* fMPtrBlk */
#ifdef SLIM_TANK_VERIFY_HARD
	if (!TTank_VerifyMPtrBlk(self)) {
		return slim_false;
	}
#endif /* defined(SLIM_TANK_VERIFY_HARD) */

	/* fCurMPtrBlk; */
	/* fMPtrIndex is even. Because only even part of fMasterPtrAndTank[] is used. */
	SLIM_TANK_VERIFY_ASSERT_RETURN(self->fMPtrIndex % 2 == 0);
	/* fPersistMPtrBound; */
	SLIM_TANK_VERIFY_ASSERT_RETURN(self->fRemainingBlocks >= 0);
	SLIM_TANK_VERIFY_ASSERT_RETURN(self->fRemainingBlocks <= self->fBlocks);

	return slim_true;
}

slim_bool
Tank_VerifyHandle(slim_handle in_handle)
{
	TTank *tank = Tank_HandleToTank(in_handle);
	void **h = (void **)in_handle;

	if (!Tank_VerifyHandleShallow(in_handle)) {
		return slim_false;
	}
	SLIM_TANK_VERIFY_ASSERT_RETURN(TTank_Verify(tank));
	SLIM_TANK_VERIFY_ASSERT_RETURN(tank->fHeapBase <= (*h));
	SLIM_TANK_VERIFY_ASSERT_RETURN((*h) < tank->fHeapBreak);
	return slim_true;
}

slim_bool
TTank_VerifyAddress(TTank *self, void *in_addr)
{
	if (in_addr < self->fHeapBase) {
		return slim_false;
	}
	if (self->fHeapBreak <= in_addr) {
		return slim_false;
	}
	return slim_true;
}

slim_bool
TTank_VerifyBlockNumber(TTank *self, slim_int in_block)
{
	slim_byte *p;
	slim_byte *q;
	slim_int heap_blocks;
	
	/* Get heap_blocks */
	p = self->fHeapBase;
	q = self->fHeapBreak;
	heap_blocks = (q - p) >> SLIM_MEMORY_BLOG;

	if (in_block == -1) {
		/* -1 is OK for sentinel */
		return slim_true;
	}
	if (in_block < 0) {
		SLIM_ASSERT(in_block >= 0);
		return slim_false;
	}
	if (heap_blocks <= in_block) {
		SLIM_ASSERT(in_block < heap_blocks);
		return slim_false;
	}
	return slim_true;
}

slim_bool
slim_tank_verify_all(void)
{
	TTank *main_tank = Tank_MainTank();
	TTank *tank = main_tank;
	slim_bool ok = slim_true;

	/* Verify all tanks. */
	do {
		/* Verify a tank. */
		if (!TTank_Verify(tank)) {
			ok = slim_false;
			break;
		}
		tank = tank->fNext;
	} while (tank != main_tank);

	/* Result */
	if (ok) {
		/* SLIM_DP(("slim_tank_verify_all: OK")); */
	} else {
		SLIM_DP(("slim_tank_verify_all: NOT OK"));
	}
	
	return ok;
}

#endif /* defined(SLIM_TANK_VERIFY) */

#endif /* defined(SLIM_CONFIG_MOD_MEMORY) */
