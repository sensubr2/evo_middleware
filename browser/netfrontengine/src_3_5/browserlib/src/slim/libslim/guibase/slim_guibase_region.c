/*
	slim_guibase_region.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/* function */

#define Region_New0()			((TRegion)slim_handle_alloc(sizeof(iTRegion)))
#define TRegion_Delete0(self)	(slim_handle_free((slim_handle)(self)))
#define TRegion_Lock(self)		((iTRegion *)slim_handle_lock((slim_handle)(self)))
#define TRegion_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TRegion_Locate(self)	((iTRegion *)slim_handle_locate((slim_handle)(self)))
#define TRegion_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define iTRegion_Initialize(iself)		(TSpecList_Initialize(&(iself)->fRectList, sizeof(TRect)))
#define iTRegion_Finalize(iself)		{TSpecList_Finalize(&(iself)->fRectList);}
#define iTRegion_MakeEmpty(iself)		{TSpecList_MakeEmpty(&(iself)->fRectList);}
#define iTRegion_IsEmpty(iself)			(TSpecList_IsEmpty(&(iself)->fRectList))
#define iTRegion_Length(iself)			(TSpecList_Length(&(iself)->fRectList))
#define iTRegion_First(iself)			(TSpecList_First(&(iself)->fRectList))
#define iTRegion_Last(iself)			(TSpecList_Last(&(iself)->fRectList))
#define iTRegion_Next(iself, pix)		(TSpecList_Next(&(iself)->fRectList, (pix)))
#define iTRegion_Prev(iself, pix)		(TSpecList_Prev(&(iself)->fRectList, (pix)))
#define iTRegion_GetItem(iself, pix, r)	(TSpecList_GetItem(&(iself)->fRectList, (pix), (r)))
#define iTRegion_SetItem(iself, pix, r)	(TSpecList_SetItem(&(iself)->fRectList, (pix), (r)))
#define iTRegion_Prepend(iself, r)		(TSpecList_Prepend(&(iself)->fRectList, (r)))
#define iTRegion_Append(iself, r)		(TSpecList_Append(&(iself)->fRectList, (r)))
#define iTRegion_Remove(iself, pix)		(TSpecList_Remove(&(iself)->fRectList, (pix)))

#define iTRegion_BeginVisit(iself, ivisit)	(TSpecList_BeginVisit(&(iself)->fRectList, slim_pix_nil, (ivisit)))
#define iTRegion_EndVisit(iself, ivisit)	(TSpecList_EndVisit(&(iself)->fRectList, (ivisit)))
#define iTRegion_VisitFirst(iself, ivisit)	((TRect *)(TSpecList_VisitFirst(&(iself)->fRectList, (ivisit))))
#define iTRegion_VisitLast(iself, ivisit)	((TRect *)(TSpecList_VisitLast(&(iself)->fRectList, (ivisit))))
#define iTRegion_VisitNext(iself, ivisit)	((TRect *)(TSpecList_VisitNext(&(iself)->fRectList, (ivisit))))
#define iTRegion_VisitPrev(iself, ivisit)	((TRect *)(TSpecList_VisitPrev(&(iself)->fRectList, (ivisit))))

/* API */

SLIM_API TRegion
Region_New(void)
{
	TRegion obj;
	iTRegion *iobj;

	SLIM_ENTER(Region_New);

	SLIM_FROM_PUSH(SLIM_GUIBASE_FROM_REGION);
	obj = Region_New0();
	if (obj == slim_nil) {
		SLIM_FROM_POP();
		return slim_nil; /* FAILD : out of memory */
	}
	iobj = TRegion_Lock(obj);
	if (!iTRegion_Initialize(iobj)) {
		TRegion_Unlock(obj);
		TRegion_Delete0(obj);
		SLIM_FROM_POP();
		return slim_nil; /* FAILD : out of memory */
	}
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	iobj->fFrom = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom);
#endif
	TRegion_Unlock(obj);
	SLIM_FROM_POP();
	return obj;
}

SLIM_API void
TRegion_Delete(TRegion self)
{
	iTRegion *iself;

	SLIM_ENTER(TRegion_Delete);

	iself = TRegion_Locate(self);
	iTRegion_Finalize(iself);
	TRegion_Unlocate(self);
	TRegion_Delete0(self);
}

SLIM_API void
TRegion_MakeEmpty(TRegion self)
{
	iTRegion *iself;

	SLIM_ENTER(TRegion_MakeEmpty);

	iself = TRegion_Locate(self);
	iTRegion_MakeEmpty(iself);
	TRegion_Unlocate(self);
}

SLIM_API slim_bool
TRegion_IsEmpty(TRegion self)
{
	iTRegion *iself;
	slim_bool empty;

	SLIM_ENTER(TRegion_IsEmpty);

	iself = TRegion_Locate(self);
	empty = iTRegion_IsEmpty(iself);
	TRegion_Unlocate(self);
	return empty;
}

SLIM_API slim_int
TRegion_Length(TRegion self)
{
	iTRegion *iself;
	slim_int len;

	SLIM_ENTER(TRegion_Length);

	iself = TRegion_Locate(self);
	len = iTRegion_Length(iself);
	TRegion_Unlocate(self);
	return len;
}

SLIM_API TRegion
TRegion_Duplicate(TRegion self)
{
	TRegion rgn;
	iTRegion *iself, *irgn;
	iTRegionVisit ivisit;
	TRect *rp;

	SLIM_ENTER(TRegion_Duplicate);

	rgn = Region_New();
	if (rgn == slim_nil) {
		return slim_nil; /* FAILD : out of memory */
	}

	iself = TRegion_Lock(self);
	if (iTRegion_BeginVisit(iself, &ivisit)) {
		irgn = TRegion_Lock(rgn);
		rp = iTRegion_VisitFirst(iself, &ivisit);
		while (rp != slim_nil) {
			if (iTRegion_Append(irgn, rp) == slim_pix_nil) {
				iTRegion_EndVisit(iself, &ivisit);
				TRegion_Unlock(rgn);
				TRegion_Delete(rgn);
				rgn = slim_nil;
				goto escape; /* FAILD : out of memory */
			}
			rp = iTRegion_VisitNext(iself, &ivisit);
		}
		TRegion_Unlock(rgn);
		iTRegion_EndVisit(iself, &ivisit);
	} else {
		/* self is empty. so do nothing. */
	}
escape:
	TRegion_Unlock(self);
	return rgn;
}

SLIM_API void
TRegion_Offset(TRegion self, slim_int in_dx, slim_int in_dy)
{
	iTRegion *iself;
	iTRegionVisit ivisit;
	TRect *rp;

	SLIM_ENTER(TRegion_Offset);

	iself = TRegion_Locate(self);
	if (iTRegion_BeginVisit(iself, &ivisit)) {
		rp = iTRegion_VisitFirst(iself, &ivisit);
		while (rp != slim_nil) {
			TRect_Offset(rp, in_dx, in_dy);
			rp = iTRegion_VisitNext(iself, &ivisit);
		}
		iTRegion_EndVisit(iself, &ivisit);
	} else {
		/* self is empty. so do nothing. */
	}
	TRegion_Unlocate(self);
}

SLIM_API slim_bool
TRegion_AddRect(TRegion self, TRect *in_r)
{
	iTRegion *iself, iwrgn;
	iTRegionVisit ivisit;
	slim_int len, i, n;
	TRect *rp, wr, ra[4];
	slim_pix pix;
	slim_bool ok;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_word fromsave;
#endif

	SLIM_ENTER(TRegion_AddRect);

	/* if in_r is empty, do nothing. */
	if (TRect_IsEmpty(in_r)) {
		return slim_true;
	}

	iself = TRegion_Lock(self);

	/* if self is empty, in_r is just added to self. */
	if (iTRegion_IsEmpty(iself)) {
		ok = (iTRegion_Append(iself, in_r) != slim_pix_nil) ? slim_true : slim_false;
		goto escape1;
	}

	/* create work iTRegion. */
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	fromsave = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom);
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) = iself->fFrom;
#endif
	ok = iTRegion_Initialize(&iwrgn);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) = fromsave;
	iwrgn.fFrom = iself->fFrom;
#endif
	if (!ok) {
		goto escape1; /* FAILD : ??? */
	}

	/* add in_r to iwrgn */
	ok = (iTRegion_Append(&iwrgn, in_r) != slim_pix_nil) ? slim_true : slim_false;
	if (!ok) {
		goto escape0; /* FAILD : out of memory */
	}

	/* collect rect that iwrgn's each rect doesn't intersect with self's each rect. */
	iTRegion_BeginVisit(iself, &ivisit); /* never empty here. */
	rp = iTRegion_VisitFirst(iself, &ivisit);
	while (rp != slim_nil) {
		/* Caution : The visit technique can't be used for iwrgn, because appennd and remove occur. */
		len = iTRegion_Length(&iwrgn);
		for (i = 0; i < len; i++) {
			pix = iTRegion_First(&iwrgn);
			iTRegion_GetItem(&iwrgn, pix, &wr);
			iTRegion_Remove(&iwrgn, pix);
			n = TRect_SubRect(&wr, rp, ra);
			while (n-- > 0) {
				ok = (iTRegion_Append(&iwrgn, &ra[n]) != slim_pix_nil) ? slim_true : slim_false;
				if (!ok) {
					iTRegion_EndVisit(iself, &ivisit);
					goto escape0; /* FAILD : out of memory */
				}
			}
		}
		rp = iTRegion_VisitNext(iself, &ivisit);
	}
	iTRegion_EndVisit(iself, &ivisit);

	/* combine self with iwrgn. */
	if (iTRegion_BeginVisit(&iwrgn, &ivisit)) {
		i = 0;
		rp = iTRegion_VisitFirst(&iwrgn, &ivisit);
		while (rp != slim_nil) {
			ok = (iTRegion_Append(iself, rp) != slim_pix_nil) ? slim_true : slim_false;
			if (!ok) {
				/* return self to the first condition. */
				while (i-- > 0) {
					pix = iTRegion_Last(iself);
					iTRegion_Remove(iself, pix);
				}
				iTRegion_EndVisit(&iwrgn, &ivisit);
				goto escape0; /* FAILD : out of memory */
			}
			i++;
			rp = iTRegion_VisitNext(&iwrgn, &ivisit);
		}
		iTRegion_EndVisit(&iwrgn, &ivisit);
	} else {
		/* iwrgn is empty. so do nothing. */
	}

escape0:
	iTRegion_Finalize(&iwrgn);
escape1:
	TRegion_Unlock(self);
	return ok;
}

SLIM_API slim_bool
TRegion_SubRect(TRegion self, TRect *in_r)
{
	iTRegion *iself, iwrgn;
	iTRegionVisit ivisit;
	TRect *rp, ra[4];
	slim_int n;
	slim_bool ok;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_word fromsave;
#endif

	SLIM_ENTER(TRegion_SubRect);

	ok = slim_true;

	iself = TRegion_Lock(self);

	/* if self is empty or in_r is empty, do nothing. */
	if (iTRegion_IsEmpty(iself) || TRect_IsEmpty(in_r)) {
		goto escape;
	}

	/* create work iTRegion. */
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	fromsave = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom);
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) = iself->fFrom;
#endif
	ok = iTRegion_Initialize(&iwrgn);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) = fromsave;
	iwrgn.fFrom = iself->fFrom;
#endif
	if (!ok) {
		goto escape; /* FAILD : ??? */
	}

	/* subtract in_r from self's each rect. */
	iTRegion_BeginVisit(iself, &ivisit); /* never empty here. */
	rp = iTRegion_VisitFirst(iself, &ivisit);
	while (rp != slim_nil) {
		n = TRect_SubRect(rp, in_r, ra);
		while (n-- > 0) {
			if (iTRegion_Append(&iwrgn, &ra[n]) == slim_pix_nil) {
				iTRegion_EndVisit(iself, &ivisit);
				iTRegion_Finalize(&iwrgn);
				ok = slim_false;
				goto escape; /* FAILD : out of memory */
			}
		}
		rp = iTRegion_VisitNext(iself, &ivisit);
	}
	iTRegion_EndVisit(iself, &ivisit);

	/* dispose self's content(s), and move iwrgn to self. */
	iTRegion_Finalize(iself);
	slim_memcpy(iself, &iwrgn, sizeof(iTRegion));

escape:
	TRegion_Unlock(self);
	return ok;
}

SLIM_API slim_bool
TRegion_IntersectRect(TRegion self, TRect *in_r)
{
	iTRegion *iself, iwrgn;
	iTRegionVisit ivisit;
	TRect *rp, wr;
	slim_bool ok;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_word fromsave;
#endif

	SLIM_ENTER(TRegion_IntersectRect);

	ok = slim_true;

	iself = TRegion_Lock(self);

	/* if in_r is empty, make self's RectList empty. */
	if (TRect_IsEmpty(in_r)) {
		iTRegion_MakeEmpty(iself);
		goto escape;
	}

	/* if self is empty, do nothing. */
	if (iTRegion_IsEmpty(iself)) {
		goto escape;
	}

	/* create work iTRegion. */
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	fromsave = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom);
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) = iself->fFrom;
#endif
	ok = iTRegion_Initialize(&iwrgn);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) = fromsave;
	iwrgn.fFrom = iself->fFrom;
#endif
	if (!ok) {
		goto escape; /* FAILD : ??? */
	}

	/* intersect self's each rect with in_r. */
	iTRegion_BeginVisit(iself, &ivisit); /* never empty here. */
	rp = iTRegion_VisitFirst(iself, &ivisit);
	while (rp != slim_nil) {
		if (TRect_IntersectRect(rp, in_r, &wr)) {
			if (iTRegion_Append(&iwrgn, &wr) == slim_pix_nil) {
				iTRegion_EndVisit(iself, &ivisit);
				iTRegion_Finalize(&iwrgn);
				ok = slim_false;
				goto escape; /* FAILD : out of memory */
			}
		}
		rp = iTRegion_VisitNext(iself, &ivisit);
	}
	iTRegion_EndVisit(iself, &ivisit);

	/* dispose self's content(s), and move iwrgn to self. */
	iTRegion_Finalize(iself);
	slim_memcpy(iself, &iwrgn, sizeof(iTRegion));

escape:
	TRegion_Unlock(self);
	return ok;
}

SLIM_API slim_bool
TRegion_IntersectRegion(TRegion self, TRegion in_rgn)
{
	iTRegion *iself, *irgn, iwrgn;
	iTRegionVisit self_ivisit, rgn_ivisit;
	TRect *rpself, *rprgn, wr;
	slim_bool ok;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_word fromsave;
#endif

	SLIM_ENTER(TRegion_IntersectRegion);

	ok = slim_true;

	iself = TRegion_Lock(self);
	irgn = TRegion_Lock(in_rgn);

	/* if self is empty, do nothing. */
	if (iTRegion_IsEmpty(iself)) {
		goto escape;
	}

	/* if in_rgn is empty, make self empty. */
	if (iTRegion_IsEmpty(irgn)) {
		iTRegion_MakeEmpty(iself);
		goto escape;
	}

	/* create work iTRegion. */
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	fromsave = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom);
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) = iself->fFrom;
#endif
	ok = iTRegion_Initialize(&iwrgn);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) = fromsave;
	iwrgn.fFrom = iself->fFrom;
#endif
	if (!ok) {
		goto escape; /* FAILD : ??? */
	}

	/* intersect self's each rect with in_rgn's each rect. */
	iTRegion_BeginVisit(iself, &self_ivisit); /* never empty here. */
	iTRegion_BeginVisit(irgn, &rgn_ivisit); /* never empty here. */
	rpself = iTRegion_VisitFirst(iself, &self_ivisit);
	while (rpself != slim_nil) {
		rprgn = iTRegion_VisitFirst(irgn, &rgn_ivisit);
		while (rprgn != slim_nil) {
			if (TRect_IntersectRect(rpself, rprgn, &wr)) {
				if (iTRegion_Append(&iwrgn, &wr) == slim_pix_nil) {
					iTRegion_EndVisit(irgn, &rgn_ivisit);
					iTRegion_EndVisit(iself, &self_ivisit);
					iTRegion_Finalize(&iwrgn);
					ok = slim_false;
					goto escape; /* FAILD : out of memory */
				}
			}
			rprgn = iTRegion_VisitNext(irgn, &rgn_ivisit);
		}
		rpself = iTRegion_VisitNext(iself, &self_ivisit);
	}
	iTRegion_EndVisit(iself, &self_ivisit);
	iTRegion_EndVisit(irgn, &rgn_ivisit);

	/* dispose self's content(s), and move iwrgn to self. */
	iTRegion_Finalize(iself);
	slim_memcpy(iself, &iwrgn, sizeof(iTRegion));

escape:
	TRegion_Unlock(self);
	TRegion_Unlock(in_rgn);
	return ok;
}

SLIM_API slim_bool
TRegion_IsIntersectRect(TRegion self, TRect *in_r)
{
	iTRegion *iself;
	iTRegionVisit ivisit;
	TRect *rp;
	slim_bool intersect;

	SLIM_ENTER(TRegion_IsIntersectRect);

	/* if in_r is empty, no intersection. */
	if (TRect_IsEmpty(in_r)) {
		return slim_false;
	}

	intersect = slim_false;
	iself = TRegion_Locate(self);
	if (iTRegion_BeginVisit(iself, &ivisit)) {
		rp = iTRegion_VisitFirst(iself, &ivisit);
		while (rp != slim_nil) {
			if (TRect_IntersectRect(rp, in_r, slim_nil)) {
				intersect = slim_true;
				break;
			}
			rp = iTRegion_VisitNext(iself, &ivisit);
		}
		iTRegion_EndVisit(iself, &ivisit);
	} else {
		/* self is empty. so no intersection. */
	}
	TRegion_Unlocate(self);
	return intersect;
}

SLIM_API void
TRegion_Sort(TRegion self, slim_bool in_horiz)
{
	iTRegion *iself;
	slim_int len, i, j;
	iTRegionVisit ivisit;
	TRect *rp1, *rp2;

	SLIM_ENTER(TRegion_Sort);

	iself = TRegion_Locate(self);

	len = iTRegion_Length(iself);
	if (len < 2) {
		goto escape;
	}

	iTRegion_BeginVisit(iself, &ivisit); /* never empty here. */
	if (in_horiz) {
		for (i = len; i >= 1; i--) {
			rp1 = iTRegion_VisitFirst(iself, &ivisit);
			rp2 = iTRegion_VisitNext(iself, &ivisit);
			for (j = 2; j <= i; j++) {
				if (rp1->fX > rp2->fX) {
					TRect_Swap(rp1, rp2);
				}
				rp1 = rp2;
				rp2 = iTRegion_VisitNext(iself, &ivisit);
			}
		}
	} else {
		for (i = len; i >= 1; i--) {
			rp1 = iTRegion_VisitFirst(iself, &ivisit);
			rp2 = iTRegion_VisitNext(iself, &ivisit);
			for (j = 2; j <= i; j++) {
				if (rp1->fY > rp2->fY) {
					TRect_Swap(rp1, rp2);
				}
				rp1 = rp2;
				rp2 = iTRegion_VisitNext(iself, &ivisit);
			}
		}
	}
	iTRegion_EndVisit(iself, &ivisit);

escape:
	TRegion_Unlocate(self);
}

SLIM_API slim_bool
TRegion_BeginVisit(TRegion self, TRegionVisit *out_visit)
{
	SLIM_ENTER(TRegion_BeginVisit);

	out_visit->fLockPtr = TRegion_Lock(self);
	if (iTRegion_BeginVisit(out_visit->fLockPtr, &out_visit->fBase)) {
		return slim_true;
	} else {
		TRegion_Unlock(self);
#ifdef SLIM_CONFIG_DEBUG
		out_visit->fLockPtr = slim_nil;
#endif
		return slim_false; /* self is empty. */
	}
}

SLIM_API void
TRegion_EndVisit(TRegion self, TRegionVisit *in_visit)
{
	SLIM_ENTER(TRegion_EndVisit);

#ifdef SLIM_CONFIG_DEBUG
	SLIM_ASSERT(in_visit->fLockPtr == TRegion_Locate(self));
	TRegion_Unlocate(self);
#endif
	iTRegion_EndVisit(in_visit->fLockPtr, &in_visit->fBase);
	TRegion_Unlock(self);
}

SLIM_API TRect *
TRegion_VisitFirst(TRegion self, TRegionVisit *inout_visit)
{
	SLIM_ENTER(TRegion_VisitFirst);

#ifdef SLIM_CONFIG_DEBUG
	SLIM_ASSERT(inout_visit->fLockPtr == TRegion_Locate(self));
	TRegion_Unlocate(self);
#endif
	return iTRegion_VisitFirst(inout_visit->fLockPtr, &inout_visit->fBase);
}

SLIM_API TRect *
TRegion_VisitLast(TRegion self, TRegionVisit *inout_visit)
{
	SLIM_ENTER(TRegion_VisitLast);

#ifdef SLIM_CONFIG_DEBUG
	SLIM_ASSERT(inout_visit->fLockPtr == TRegion_Locate(self));
	TRegion_Unlocate(self);
#endif
	return iTRegion_VisitLast(inout_visit->fLockPtr, &inout_visit->fBase);
}

SLIM_API TRect *
TRegion_VisitNext(TRegion self, TRegionVisit *inout_visit)
{
	SLIM_ENTER(TRegion_VisitNext);

#ifdef SLIM_CONFIG_DEBUG
	SLIM_ASSERT(inout_visit->fLockPtr == TRegion_Locate(self));
	TRegion_Unlocate(self);
#endif
	return iTRegion_VisitNext(inout_visit->fLockPtr, &inout_visit->fBase);
}

SLIM_API TRect *
TRegion_VisitPrev(TRegion self, TRegionVisit *inout_visit)
{
	SLIM_ENTER(TRegion_VisitPrev);

#ifdef SLIM_CONFIG_DEBUG
	SLIM_ASSERT(inout_visit->fLockPtr == TRegion_Locate(self));
	TRegion_Unlocate(self);
#endif
	return iTRegion_VisitPrev(inout_visit->fLockPtr, &inout_visit->fBase);
}

#ifdef SLIM_CONFIG_DEBUG
void
TRegion_DebugDump(TRegion self)
{
	iTRegion *iself;
	iTRegionVisit ivisit;
	TRect *rp;

	SLIM_ENTER(TRegion_DebugDump);

	iself = TRegion_Locate(self);
	if (iTRegion_BeginVisit(iself, &ivisit)) {
		rp = iTRegion_VisitFirst(iself, &ivisit);
		while (rp != slim_nil) {
			SLIM_DP(("(%d, %d, %d, %d)", rp->fX, rp->fY, rp->fWidth, rp->fHeight));
			rp = iTRegion_VisitNext(iself, &ivisit);
		}
		iTRegion_EndVisit(iself, &ivisit);
	} else {
		/* self is empty. so do nothing. */
	}
	TRegion_Unlocate(self);
}
#endif
