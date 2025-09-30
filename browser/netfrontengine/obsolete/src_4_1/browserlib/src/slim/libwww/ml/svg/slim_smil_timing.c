/*
	slim_smil_timing.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/libcore.h>
#include <slim/private/www/ml/svg/smiltmng.h>

#ifdef SLIM_CONFIG_USE_SVG

/* out_val := in_dur * in_count */
static slim_int
SMILTimingDurValue_Mul(TSMILTimingDurValue *in_dur, TSMILTimingCountValue *in_count, TSMILTimingDurValue *out_val)
{
	slim_int len, count;
	slim_int res;

	if (!TSMILTimingDurValue_IsDefined(in_dur) || !TSMILTimingCountValue_IsDefined(in_count)) {
		TSMILTimingDurValue_SetIndefinite(out_val);
		return SLIM_E_OK;
	}

	len = TSMILTimingDurValue_Length(in_dur);
	count = TSMILTimingCountValue_Iteration(in_count);

	/* TODO: check overflow */
	res = SLIM_FIXED_POINT_INT(SLIM_FIXED_POINT_IMUL(len, count));
	TSMILTimingDurValue_SetLength(out_val, res);

	return SLIM_E_OK;
}

/* out_val := MIN(in_val1, in_val2) */
static void
SMILTimingDurValue_Min(TSMILTimingDurValue *in_val1, TSMILTimingDurValue *in_val2, TSMILTimingDurValue *out_val)
{
	SLIM_ASSERT(TSMILTimingDurValue_IsIndefinite(in_val1) || TSMILTimingDurValue_IsDefined(in_val1));
	SLIM_ASSERT(TSMILTimingDurValue_IsIndefinite(in_val2) || TSMILTimingDurValue_IsDefined(in_val2));

	if (TSMILTimingDurValue_IsIndefinite(in_val1) ||
		TSMILTimingDurValue_Length(in_val1) > TSMILTimingDurValue_Length(in_val2)) {
		slim_memcpy(out_val, in_val2, sizeof(TSMILTimingDurValue));
		return;
	}

	if (TSMILTimingDurValue_IsIndefinite(in_val2) ||
		TSMILTimingDurValue_Length(in_val1) < TSMILTimingDurValue_Length(in_val2)) {
		slim_memcpy(out_val, in_val1, sizeof(TSMILTimingDurValue));
		return;
	}

	SLIM_ASSERT(slim_false);
	TSMILTimingDurValue_SetIndefinite(out_val);
}

slim_bool
TSMILTimingCondition_IsEqual(TSMILTimingCondition *self, TSMILTimingCondition *in_comp)
{
	slim_bool bret;

	if (TSMILTimingCondition_Type(self) != TSMILTimingCondition_Type(in_comp))
		return slim_false;

	switch (TSMILTimingCondition_Type(self)) {
	case SLIM_SMIL_TIMING_CONDITION_OFFSET:
		bret = (self->uOffset.fOffset == in_comp->uOffset.fOffset);
		break;
	case SLIM_SMIL_TIMING_CONDITION_SYNCBASE:
		bret = (self->uSyncbase.fTarget.off == in_comp->uSyncbase.fTarget.off);
		bret = bret & (self->uSyncbase.fTarget.len == in_comp->uSyncbase.fTarget.len);
		bret = bret & (self->uSyncbase.fRefTypeID == in_comp->uSyncbase.fRefTypeID);
		bret = bret & (self->uSyncbase.fOffset == in_comp->uSyncbase.fOffset);
		break;
	case SLIM_SMIL_TIMING_CONDITION_INDEFINITE:
		bret = TSMILTimingCondition_IsIndefinite(in_comp);
		break;
	case SLIM_SMIL_TIMING_CONDITION_EVENT:
		bret = (self->uEvent.fTarget.off == in_comp->uEvent.fTarget.off);
		bret = bret & (self->uEvent.fTarget.len == in_comp->uEvent.fTarget.len);
		bret = bret & (self->uEvent.fRefTypeID == in_comp->uEvent.fRefTypeID);
		bret = bret & (self->uEvent.fOffset == in_comp->uEvent.fOffset);
		break;
	case SLIM_SMIL_TIMING_CONDITION_REPEAT:
		bret = (self->uRepeat.fTarget.off == in_comp->uRepeat.fTarget.off);
		bret = bret & (self->uRepeat.fTarget.len == in_comp->uRepeat.fTarget.len);
		bret = bret & (self->uRepeat.fIteration == in_comp->uRepeat.fIteration);
		bret = bret & (self->uRepeat.fOffset == in_comp->uRepeat.fOffset);
		break;
	case SLIM_SMIL_TIMING_CONDITION_ACCESSKEY:
		bret = (self->uAccesskey.fTarget.off == in_comp->uAccesskey.fTarget.off);
		bret = bret & (self->uAccesskey.fTarget.len == in_comp->uAccesskey.fTarget.len);
		bret = bret & (self->uAccesskey.fChar == in_comp->uAccesskey.fChar);
		bret = bret & (self->uAccesskey.fOffset == in_comp->uAccesskey.fOffset);
		break;
	case SLIM_SMIL_TIMING_CONDITION_WALLCLOCK:
		SLIM_DP(("Wallclock-value not supported"));
		bret = slim_false;
		break;
	default:
		SLIM_ASSERT(slim_false);
		bret = slim_false;
	}

	return bret;
}


static slim_int
TSMILTimingItem_GetResolvedEndTime(TSMILTimingItem *self, TSMILTimingManager *in_manager)
{
	slim_pix cond_pix;
	TSMILTimingCondition *cond;
	slim_int end_time;

	cond_pix = TSMILTimingItem_FirstEndCondition(self);
	if (!cond_pix)
		return SLIM_INT_MAX;

	cond = TSMILTimingManager_LocateItem(in_manager, cond_pix);
	end_time = TSMILTimingCondition_ResolvedTime(cond);
	TSMILTimingManager_UnlocateItem(in_manager, cond_pix);

	return end_time;
}

static void
TSMILTimingItem_GetSimpleDur(TSMILTimingItem *self, TSMILTimingDurValue *out_dur)
{
	if (TSMILTimingItem_IsDurImplicit(self) || TSMILTimingItem_IsDurIndefinite(self)) {
		TSMILTimingDurValue_SetIndefinite(out_dur);
		return;
	}

	SLIM_ASSERT(TSMILTimingItem_IsDurDefined(self));
	slim_memcpy(out_dur, TSMILTimingItem_Dur(self), sizeof(TSMILTimingDurValue));
}


/* Intermediate Active Duration */
static slim_int
TSMILTimingItem_GetIAD(TSMILTimingItem *self, TSMILTimingDurValue *out_iad)
{
	slim_int iret;
	TSMILTimingDurValue *rpt_dur;
	TSMILTimingCountValue *rpt_cnt;
	TSMILTimingDurValue p0;  /* simpleDur */
	TSMILTimingDurValue p1;  /* simpleDur * repeatCount */
	TSMILTimingDurValue p2;  /* repeatDur */

	rpt_dur = TSMILTimingItem_RepeatDur(self);
	rpt_cnt = TSMILTimingItem_RepeatCount(self);

	TSMILTimingItem_GetSimpleDur(self, &p0);

	if (TSMILTimingCountValue_IsDefined(rpt_cnt)) {
		iret = SMILTimingDurValue_Mul(&p0, rpt_cnt, &p1);
		if (SLIM_E_OK != iret)
			return iret;
	} else {
		TSMILTimingDurValue_SetIndefinite(&p1);
	}

	if (TSMILTimingDurValue_IsDefined(rpt_dur)) {
		slim_memcpy(&p2, rpt_dur, sizeof(TSMILTimingDurValue));
	} else {
		TSMILTimingDurValue_SetIndefinite(&p2);
	}

	if (TSMILTimingDurValue_IsDefined(&p0) && TSMILTimingDurValue_Length(&p0) == 0) {
		TSMILTimingDurValue_SetLength(out_iad, 0);
		return SLIM_E_OK;
	}

	if (TSMILTimingItem_IsRepeatDurImplicit(self) && TSMILTimingItem_IsRepeatCountImplicit(self)) {
		slim_memcpy(out_iad, &p0, sizeof(TSMILTimingDurValue));
		return SLIM_E_OK;
	}

	SMILTimingDurValue_Min(&p1, &p2, out_iad);
	return SLIM_E_OK;
}

static void
TSMILTimingItem_GetBeginEndDiff(TSMILTimingItem *self, TSMILTimingManager *in_manager, slim_int in_begin, TSMILTimingDurValue *out_diff)
{
	slim_int end, diff;

	if (!TSMILTimingItem_IsEndResolved(self)) {
		TSMILTimingDurValue_SetIndefinite(out_diff);
		return;
	}

	end = TSMILTimingItem_GetResolvedEndTime(self, in_manager);
	diff = SLIM_MAX(end - in_begin, 0);

	TSMILTimingDurValue_SetLength(out_diff, diff);
}

static slim_int
TSMILTimingItem_GetPAD(TSMILTimingItem *self, TSMILTimingManager *in_manager, slim_int in_begin, TSMILTimingDurValue *out_pad)
{
	slim_int iret;
	TSMILTimingDurValue iad;
	TSMILTimingDurValue begin_end;

	if (TSMILTimingItem_EndValueList(self) &&
		TSMILTimingItem_IsDurImplicit(self) &&
		TSMILTimingItem_IsRepeatDurImplicit(self) &&
		TSMILTimingItem_IsRepeatCountImplicit(self)) {
		if (TSMILTimingItem_IsEndResolved(self)) {
			TSMILTimingItem_GetBeginEndDiff(self, in_manager, in_begin, out_pad);
			return SLIM_E_OK;
		}
		TSMILTimingDurValue_SetIndefinite(out_pad);
		return SLIM_E_OK;
	}

	if (!TSMILTimingItem_EndValueList(self)) {
		iret = TSMILTimingItem_GetIAD(self, out_pad);
		if (SLIM_E_OK != iret)
			return iret;
		return SLIM_E_OK;
	}

	SLIM_ASSERT(!TSMILTimingItem_IsDurImplicit(self) || !TSMILTimingItem_IsRepeatDurImplicit(self) || !TSMILTimingItem_IsRepeatCountImplicit(self));

	TSMILTimingItem_GetBeginEndDiff(self, in_manager, in_begin, &begin_end);
	TSMILTimingItem_GetIAD(self, &iad);
	SMILTimingDurValue_Min(&iad, &begin_end, out_pad);

	return SLIM_E_OK;
}

slim_int
TSMILTimingItem_GetActiveDuration(TSMILTimingItem *self, TSMILTimingManager *in_manager, slim_int in_begin, TSMILTimingDurValue *out_ad)
{
	slim_int iret;
	TSMILTimingDurValue pad;

	iret = TSMILTimingItem_GetPAD(self, in_manager, in_begin, &pad);
	if (iret != SLIM_E_OK)
		return iret;

	*out_ad = pad;
	return SLIM_E_OK;
}



/*
 * TSMILTimingValueDB
 */
static slim_opaque
TSMILTimingHashItem_GetHashKey(void *in_located_item)
{
	TSMILTimingHashItem *self = (TSMILTimingHashItem *)in_located_item;
	return (slim_opaque)&self->fTarget;
}

static slim_int
TSMILTimingHashItem_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	TSMILTimingValueDB *db = (TSMILTimingValueDB *)in_key_coll;
	slim_offlen *offlen = (slim_offlen *)in_item_key;
	slim_char *s;
	slim_int len, hash;

	s = TSMILTimingValueDB_LockContentString(db, offlen->off);
	len = offlen->len;
	hash = slim_ss_hash(s, len);
	TSMILTimingValueDB_UnlockContentString(db);
	return hash;
}

static slim_int
TSMILTimingHashItem_ExtHash(slim_opaque in_ext_key)
{
	slim_split_ss *ss = (slim_split_ss *)in_ext_key;
	return slim_ss_hash(ss->s, ss->len);
}

static slim_bool
TSMILTimingHashItem_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, slim_int in_full_hash)
{
	TSMILTimingValueDB *db = (TSMILTimingValueDB *)in_key_coll;
	slim_offlen *offlen = (slim_offlen *)in_item_key;
	slim_split_ss *ss = (slim_split_ss *)in_ext_key;
	slim_char *key;
	slim_int len;
	slim_bool res;

	key = TSMILTimingValueDB_LockContentString(db, offlen->off);
	len = offlen->len;
	res = slim_ss_streq_ss(ss->s, ss->len, key, len);
	TSMILTimingValueDB_UnlockContentString(db);
	return res;
}

static void *
TSMILTimingHashItem_HashLock(slim_opaque in_item_coll, slim_opaque in_item)
{
	TSMILTimingValueDB *db = (TSMILTimingValueDB *)in_item_coll;
	return TSMILTimingValueDB_LockItem(db, (slim_pix)in_item);
}

static void
TSMILTimingHashItem_HashUnlock(slim_opaque in_item_coll, slim_opaque in_item)
{
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
	TSMILTimingValueDB_UnlockItem((TSMILTimingValueDB *)in_item_coll, (slim_pix)in_item);
#else
	TSMILTimingValueDB *db = (TSMILTimingValueDB *)in_item_coll;

	TSMILTimingValueDB_UnlockItem(db, (slim_pix)in_item);
#endif	
}

static slim_bool
TSMILTimingValueDB_Initialize(TSMILTimingValueDB *self, TSMILTimingManager *in_manager)
{
	slim_pix root;

	if (!TSMILTimingValueTree_Initialize(&self->fTree))
		return slim_false;

	root = TSMILTimingValueDB_NewItem(self, 1);
	if (!root) {
		TSMILTimingValueTree_Finalize(&self->fTree);
		return slim_false;
	}
	TSMILTimingValueTree_SetRoot(&self->fTree, root);

	THash_Initialize(&self->fHash, SLIM_SMIL_TIMING_VALUE_DB_TABLE_SIZE, 
					 SLIM_OFFSETOF(TSMILTimingHashItem, fNext),
					 (slim_opaque)self, (slim_opaque)self, 
					 TSMILTimingHashItem_GetHashKey, TSMILTimingHashItem_ItemHash,
					 TSMILTimingHashItem_ExtHash, TSMILTimingHashItem_HashEqual,
					 TSMILTimingHashItem_HashLock, TSMILTimingHashItem_HashUnlock,
					 self->fHashTable);

	self->fTimingManager = in_manager;

	return slim_true;
}

static void
TSMILTimingValueDB_Finalize(TSMILTimingValueDB *self)
{
	THash_Finalize(&self->fHash);
	TSMILTimingValueTree_Finalize(&self->fTree);
}

static slim_bool
TSMILTimingValueDB_Register(TSMILTimingValueDB *self, slim_pix in_item_pix, slim_pix in_cond_pix, slim_offlen *in_target, slim_int in_type, slim_int in_iteration, slim_int in_offset)
{
	TSMILEventListener *listener;
	TSMILTimingHashItem *hash_item;
	slim_pix listener_pix;
	slim_pix hash_item_pix;
	slim_split_ss target_ss;
	slim_char *contstr;
	slim_int hash;

	listener_pix = TSMILTimingValueDB_NewItem(self, sizeof(TSMILEventListener));
	if (!listener_pix)
		return slim_false;

	listener = TSMILTimingValueDB_LockItem(self, listener_pix);
	listener->fRecieverItem = in_item_pix;
	listener->fRecieverCondition = in_cond_pix;
	listener->fRefTypeID = in_type;
	listener->fIteration = in_iteration;
	listener->fOffset = in_offset;
	TSMILTimingValueDB_UnlockItem(self, listener_pix);

	contstr = TSMILTimingValueDB_LockContentString(self, 0);
	target_ss.s = contstr + in_target->off;
	target_ss.len = in_target->len;
	TSMILTimingValueDB_UnlockContentString(self);

	hash_item_pix = TSMILTimingValueDB_Find(self, &target_ss, &hash);
	if (!hash_item_pix) {
		hash_item_pix = TSMILTimingValueDB_NewItem(self, sizeof(TSMILTimingHashItem));
		if (!hash_item_pix) {
			TSMILTimingValueDB_UnlockContentString(self);
			TSMILTimingValueDB_RemoveItem(self, listener_pix);
			return slim_false;
		}
		hash_item = TSMILTimingValueDB_LockItem(self, hash_item_pix);
		hash_item->fTarget.off = in_target->off;
		hash_item->fTarget.len = in_target->len;
		TSMILTimingValueDB_Insert(self, hash_item_pix, hash_item, hash);
		TSMILTimingValueDB_UnlockItem(self, hash_item_pix);
	}

	TSMILTimingValueDB_ChainValueItem(self, hash_item_pix, listener_pix);

	return slim_true;
}

static slim_bool
TSMILTimingManager_RegisterAccesskeyListener(TSMILTimingManager *self, slim_pix in_item_pix, slim_pix in_cond_pix)
{
	TSMILTimingValueDB *db;
	TSMILTimingCondition *cond;
	slim_bool res;
	TSMILTimingCondition_Accesskey *cond_acskey;

	db = TSMILTimingManager_TimingValueDB(self);
	cond = TSMILTimingManager_LockItem(self, in_cond_pix);
	SLIM_ASSERT(TSMILTimingCondition_IsAccesskey(cond));

	cond_acskey = (TSMILTimingCondition_Accesskey *)cond;
	res = TSMILTimingValueDB_Register(db, in_item_pix, in_cond_pix, &cond_acskey->fTarget, SLIM_SMIL_TIMING_REF_TYPE_ACCESSKEY, 0, cond_acskey->fOffset);
	TSMILTimingManager_UnlockItem(self, in_cond_pix);

	return res;
}

static slim_bool
TSMILTimingManager_RegisterEventListener(TSMILTimingManager *self, slim_pix in_item_pix, slim_pix in_cond_pix)
{
	TSMILTimingValueDB *db;
	TSMILTimingCondition *cond;
	TSMILTimingCondition_Event *cond_evt;
	slim_bool res;

	db = TSMILTimingManager_TimingValueDB(self);
	cond = TSMILTimingManager_LockItem(self, in_cond_pix);
	SLIM_ASSERT(TSMILTimingCondition_IsEvent(cond));

	cond_evt = (TSMILTimingCondition_Event *)cond;
	res = TSMILTimingValueDB_Register(db, in_item_pix, in_cond_pix, &cond_evt->fTarget, cond_evt->fRefTypeID, 0, cond_evt->fOffset);
	TSMILTimingManager_UnlockItem(self, in_cond_pix);

	return res;
}

static slim_bool
TSMILTimingManager_RegisterSyncbaseListener(TSMILTimingManager *self, slim_pix in_item_pix, slim_pix in_cond_pix)
{
	TSMILTimingValueDB *db;
	TSMILTimingCondition *cond;
	TSMILTimingCondition_Syncbase *cond_sync;
	slim_bool res;

	db = TSMILTimingManager_TimingValueDB(self);
	cond = TSMILTimingManager_LockItem(self, in_cond_pix);
	SLIM_ASSERT(TSMILTimingCondition_IsSyncbase(cond));

	cond_sync = (TSMILTimingCondition_Syncbase *)cond;
	SLIM_ASSERT(cond_sync->fTarget.len > 0);
	res = TSMILTimingValueDB_Register(db, in_item_pix, in_cond_pix, &cond_sync->fTarget, cond_sync->fRefTypeID, 0, cond_sync->fOffset);
	TSMILTimingManager_UnlockItem(self, in_cond_pix);

	return res;
}

static slim_bool
TSMILTimingManager_RegisterRepeatListener(TSMILTimingManager *self, slim_pix in_item_pix, slim_pix in_cond_pix)
{
	TSMILTimingValueDB *db;
	TSMILTimingCondition *cond;
	TSMILTimingCondition_Repeat *cond_rep;
	slim_bool res;

	db = TSMILTimingManager_TimingValueDB(self);
	cond = TSMILTimingManager_LockItem(self, in_cond_pix);
	SLIM_ASSERT(TSMILTimingCondition_IsRepeat(cond));

	cond_rep = (TSMILTimingCondition_Repeat *)cond;
	res = TSMILTimingValueDB_Register(db, in_item_pix, in_cond_pix, &cond_rep->fTarget, SLIM_SMIL_TIMING_REF_TYPE_REPEAT, cond_rep->fIteration, cond_rep->fOffset);
	TSMILTimingManager_UnlockItem(self, in_cond_pix);

	return res;
}

static slim_pix
TSMILTimingManager_GetListenerListPix(TSMILTimingManager *self, slim_pix in_item_pix)
{
	TSMILTimingItem *item;
	slim_offlen *id;
	slim_char *contstr;
	slim_split_ss target_ss;
	slim_pix hash_item_pix;
	slim_int hash;
	TSMILTimingValueDB *db;

	db = TSMILTimingManager_TimingValueDB(self);
	item = TSMILTimingManager_LockItem(self, in_item_pix);
	contstr = TSMILTimingManager_LockContentString(self, 0);
	id = TSMILTimingItem_ID(item);
	target_ss.s = id->off + contstr;
	target_ss.len = id->len;
	hash_item_pix = TSMILTimingValueDB_Find(db, &target_ss, &hash);
	TSMILTimingManager_UnlockContentString(self);
	TSMILTimingManager_UnlockItem(self, in_item_pix);

	return hash_item_pix;
}

static slim_pix
TSMILTimingManager_GetListenerListPixBySS(TSMILTimingManager *self, slim_char *in_s, slim_int in_len)
{
	slim_split_ss target_ss;
	slim_pix hash_item_pix;
	slim_int hash;
	TSMILTimingValueDB *db;

	db = TSMILTimingManager_TimingValueDB(self);
	target_ss.s = in_s;
	target_ss.len = in_len;
	hash_item_pix = TSMILTimingValueDB_Find(db, &target_ss, &hash);

	return hash_item_pix;
}

static void
TSMILTimingManager_RemoveTimer(TSMILTimingManager *self, slim_pix in_timer_pix)
{
	SLIM_ASSERT(self->fTimerList);

	if (self->fNextTimer == in_timer_pix) {
		self->fNextTimer = TSMILTimingManager_NextItem(self, self->fNextTimer);
	}
	TSMILTimingManager_RemoveItem(self, in_timer_pix);
}


static void
TSMILTimingManager_InsertTimer(TSMILTimingManager *self, slim_pix in_timer_pix)
{
	TSMILTimingTimer *timer;
	TSMILTimingTimer *timer_old;
	slim_pix old_timer_pix;
	slim_int expire_time;
	slim_int expire_time_old;

	SLIM_ASSERT(self->fTimerList);

	timer = TSMILTimingManager_LocateItem(self, in_timer_pix);
	expire_time = timer->fExpireTime;
	TSMILTimingManager_UnlocateItem(self, in_timer_pix);

	if (!self->fNextTimer) {
		TSMILTimingManager_ChainChildLast(self, self->fTimerList, in_timer_pix);
		self->fNextTimer = in_timer_pix;
		return;
	}

	timer_old = TSMILTimingManager_LocateItem(self, self->fNextTimer);
	expire_time_old = timer_old->fExpireTime;
	TSMILTimingManager_UnlocateItem(self, self->fNextTimer);
	if (expire_time < expire_time_old) {
		TSMILTimingManager_ChainChildBefore(self, self->fTimerList, self->fNextTimer, in_timer_pix);
		self->fNextTimer = in_timer_pix;
		return;
	}

	old_timer_pix = TSMILTimingManager_NextItem(self, self->fNextTimer);
	/* ugh! linear search */
	while (old_timer_pix) {
		timer_old = TSMILTimingManager_LocateItem(self, old_timer_pix);
		expire_time_old = timer_old->fExpireTime;
		TSMILTimingManager_UnlocateItem(self, old_timer_pix);
		if (expire_time_old > expire_time) {
			TSMILTimingManager_ChainChildBefore(self, self->fTimerList, old_timer_pix, in_timer_pix);
			return;
		}
		old_timer_pix = TSMILTimingManager_NextItem(self, old_timer_pix);
	}

	TSMILTimingManager_ChainChildLast(self, self->fTimerList, in_timer_pix);
}

static slim_pix
TSMILTimingManager_RegisterTimerX(TSMILTimingManager *self, slim_int in_type, slim_int in_expire_time, slim_pix in_timing_item, slim_pix in_cond_pix)
{
	slim_pix timer_pix;
	TSMILTimingTimer *timer;

	SLIM_ASSERT(self->fTimerList);

	timer_pix = TSMILTimingManager_NewItem(self, sizeof(TSMILTimingTimer));
	if (!timer_pix)
		return slim_pix_nil;
	timer = TSMILTimingManager_LocateItem(self, timer_pix);
	timer->fType = in_type;
	timer->fExpireTime = in_expire_time;
	timer->fTimingCondition = in_cond_pix;
	timer->fTimingItem = in_timing_item;
	TSMILTimingManager_UnlocateItem(self, timer_pix);
	TSMILTimingManager_InsertTimer(self, timer_pix);

	return timer_pix;
}

#define TSMILTimingManager_RegisterDurTimer(self, in_type, in_dur, in_base_time, in_timing_item) TSMILTimingManager_RegisterTimerX(self, in_type, (in_dur + in_base_time), in_timing_item, slim_pix_nil)

#define TSMILTimingManager_RegisterAbsTimer(self, in_type, in_expire_time, in_timing_item, in_cond_pix) TSMILTimingManager_RegisterTimerX(self, in_type, in_expire_time, in_timing_item, in_cond_pix)


static slim_bool
TSMILTimingManager_IsBeginCondition(TSMILTimingManager *self, slim_pix in_item_pix, slim_pix in_cond_pix)
{
	slim_bool is_begin;
	slim_pix parent_pix;
	TSMILTimingItem *item;

	parent_pix = TSMILTimingManager_ParentItem(self, in_cond_pix);
	item = TSMILTimingManager_LocateItem(self, in_item_pix);
	if (item->fBeginValueList == parent_pix) {
		is_begin = slim_true;
	} else {
		SLIM_ASSERT(item->fEndValueList == parent_pix);
		is_begin = slim_false;
	}
	TSMILTimingManager_UnlocateItem(self, in_item_pix);

	return is_begin;
}

static slim_bool
TSMILTimingItem_IsRestartable(TSMILTimingItem *self)
{
	if (TSMILTimingItem_Restart(self) == SLIM_SMIL_TIMING_RESTART_ALWAYS)
		return slim_true;

	if (TSMILTimingItem_Restart(self) == SLIM_SMIL_TIMING_RESTART_NEVER)
		return slim_false;

	if (TSMILTimingItem_Restart(self) == SLIM_SMIL_TIMING_RESTART_WHENNOTACTIVE && !TSMILTimingItem_IsStateActive(self))
		return slim_true;

	return slim_false;
}

static slim_bool
TSMILTimingManager_NotifyChangeState(TSMILTimingManager *self, slim_pix in_item_pix, slim_int in_ref_type, slim_int in_iteration, slim_int in_resolved_time)
{
	slim_pix listener_list;
	slim_pix listener_pix;
	TSMILTimingValueDB *db;
	TSMILEventListener *listener;
	slim_int timer_type;
	slim_pix timer_pix;

	SLIM_ASSERT(self->fContentString);

	listener_list = TSMILTimingManager_GetListenerListPix(self, in_item_pix);
	if (!listener_list)
		return slim_true;

	db = TSMILTimingManager_TimingValueDB(self);
	listener_pix = TSMILTimingValueDB_FirstChild(db, listener_list);
	while (listener_pix) {
		listener = TSMILTimingValueDB_LockItem(db, listener_pix);

		if (listener->fRefTypeID == in_ref_type) {
			if ((in_ref_type == SLIM_SMIL_TIMING_REF_TYPE_REPEAT) && (listener->fIteration != in_iteration)) {
				TSMILTimingValueDB_UnlockItem(db, listener_pix);
				listener_pix = TSMILTimingValueDB_NextItem(db, listener_pix);
				continue;
			}
			if (TSMILTimingManager_IsBeginCondition(self, listener->fRecieverItem, listener->fRecieverCondition)) {
				/* TODO: check restartable */
				slim_bool restartable;
				TSMILTimingItem* item;
				item = TSMILTimingManager_LocateItem(self, in_item_pix);
				restartable = TSMILTimingItem_IsRestartable(item);
				TSMILTimingManager_UnlocateItem(self, in_item_pix);

				if (!restartable) {
					TSMILTimingValueDB_UnlockItem(db, listener_pix);
					listener_pix = TSMILTimingValueDB_NextItem(db, listener_pix);
					continue;
				}

				switch (in_ref_type) {
				case SLIM_SMIL_TIMING_REF_TYPE_BEGIN:
				case SLIM_SMIL_TIMING_REF_TYPE_END:
					timer_type = SLIM_SMIL_TIMING_TIMER_SYNCBASE_BEGIN;
					break;
				case SLIM_SMIL_TIMING_REF_TYPE_BEGINEVENT:
				case SLIM_SMIL_TIMING_REF_TYPE_ENDEVENT:
				case SLIM_SMIL_TIMING_REF_TYPE_ACTIVATEEVENT:
				case SLIM_SMIL_TIMING_REF_TYPE_FOCUSINEVENT:
				case SLIM_SMIL_TIMING_REF_TYPE_FOCUSOUTEVENT:
				case SLIM_SMIL_TIMING_REF_TYPE_ACCESSKEY:
				case SLIM_SMIL_TIMING_REF_TYPE_REPEAT:
				case SLIM_SMIL_TIMING_REF_TYPE_KEYDOWNEVENT:
				case SLIM_SMIL_TIMING_REF_TYPE_KEYUPEVENT:
					timer_type = SLIM_SMIL_TIMING_TIMER_EVENT_BEGIN;
					break;
				default:
					SLIM_ASSERT(slim_false);
					timer_type = SLIM_SMIL_TIMING_TIMER_EVENT_BEGIN;
				}
			} else {
				switch (in_ref_type) {
				case SLIM_SMIL_TIMING_REF_TYPE_BEGIN:
				case SLIM_SMIL_TIMING_REF_TYPE_END:
					timer_type = SLIM_SMIL_TIMING_TIMER_SYNCBASE_END;
					break;
				case SLIM_SMIL_TIMING_REF_TYPE_BEGINEVENT:
				case SLIM_SMIL_TIMING_REF_TYPE_ENDEVENT:
				case SLIM_SMIL_TIMING_REF_TYPE_ACTIVATEEVENT:
				case SLIM_SMIL_TIMING_REF_TYPE_FOCUSINEVENT:
				case SLIM_SMIL_TIMING_REF_TYPE_FOCUSOUTEVENT:
				case SLIM_SMIL_TIMING_REF_TYPE_ACCESSKEY:
				case SLIM_SMIL_TIMING_REF_TYPE_REPEAT:
				case SLIM_SMIL_TIMING_REF_TYPE_KEYDOWNEVENT:
				case SLIM_SMIL_TIMING_REF_TYPE_KEYUPEVENT:
					timer_type = SLIM_SMIL_TIMING_TIMER_EVENT_END;
					break;
				default:
					SLIM_ASSERT(slim_false);
					timer_type = SLIM_SMIL_TIMING_TIMER_EVENT_END;
				}
			}
			timer_pix = TSMILTimingManager_RegisterAbsTimer(self, timer_type, listener->fOffset + in_resolved_time, listener->fRecieverItem, listener->fRecieverCondition);
			if (slim_pix_nil == timer_pix) {
				/* ignore */
			}
		}

		TSMILTimingValueDB_UnlockItem(db, listener_pix);
		listener_pix = TSMILTimingValueDB_NextItem(db, listener_pix);
	}
	return slim_true;
}


static slim_bool
TSMILTimingManager_NotifySyncbase(TSMILTimingManager *self, slim_pix in_item_pix, slim_int in_ref_type, slim_int in_resolved_time)
{
	SLIM_ASSERT(in_ref_type == SLIM_SMIL_TIMING_REF_TYPE_BEGIN || in_ref_type == SLIM_SMIL_TIMING_REF_TYPE_END);

	return TSMILTimingManager_NotifyChangeState(self, in_item_pix, in_ref_type, 0, in_resolved_time);
}

static slim_bool
TSMILTimingManager_NotifyRepeat(TSMILTimingManager *self, slim_pix in_item_pix, slim_int in_iteration, slim_int in_resolved_time)
{
	TSMILTimingItem* item;

	item = TSMILTimingManager_LocateItem(self, in_item_pix);
	TSMILTimingItem_SetTransFlag(item, SLIM_SMIL_TIMING_FLAG_TRANS_REPEATED);
	TSMILTimingManager_UnlocateItem(self, in_item_pix);

	return TSMILTimingManager_NotifyChangeState(self, in_item_pix, SLIM_SMIL_TIMING_REF_TYPE_REPEAT, in_iteration, in_resolved_time);
}

static void
TSMILTimingCondition_Tidy(TSMILTimingCondition *self)
{
	self->uObject.fLastMatchedTime = SLIM_INT_MAX;
}

static void
TSMILTimingManager_TidyConditions(TSMILTimingManager *self, TSMILTimingItem *in_item)
{
	slim_pix cond_pix;
	TSMILTimingCondition *cond;

	if (in_item->fBeginValueList) {
		cond_pix = TSMILTimingManager_FirstChild(self, in_item->fBeginValueList);
		while (cond_pix) {
			cond = TSMILTimingManager_LocateItem(self, cond_pix);
			TSMILTimingCondition_Tidy(cond);
			TSMILTimingManager_UnlocateItem(self, cond_pix);
			cond_pix = TSMILTimingManager_NextItem(self, cond_pix);
		}
	}

	if (in_item->fEndValueList) {
		cond_pix = TSMILTimingManager_FirstChild(self, in_item->fEndValueList);
		while (cond_pix) {
			cond = TSMILTimingManager_LocateItem(self, cond_pix);
			TSMILTimingCondition_Tidy(cond);
			TSMILTimingManager_UnlocateItem(self, cond_pix);
			cond_pix = TSMILTimingManager_NextItem(self, cond_pix);
		}
	}
}



/*
 *  TSMILTimingManager
 */
slim_bool
TSMILTimingManager_Initialize(TSMILTimingManager *self, slim_vhandle in_contstr)
{
	slim_pix timing_item_pix;
	slim_pix timer_list_pix;
	slim_pix active_list_pix;

	SLIM_ASSERT(in_contstr);

	if (!TSMILTimingTree_Initialize(&self->fTree))
		return slim_false;

	if (!TSMILTimingValueDB_Initialize(&self->fTimingValueDB, self)) {
		TSMILTimingTree_Finalize(&self->fTree);
		return slim_false;
	}

	self->fContentString = in_contstr;

	timing_item_pix = TSMILTimingManager_NewItem(self, 1);
	if (!timing_item_pix) {
		TSMILTimingTree_Finalize(&self->fTree);
		TSMILTimingValueDB_Finalize(&self->fTimingValueDB);
		return slim_false;
	}
	self->fTimingItemList = timing_item_pix;

	timer_list_pix = TSMILTimingManager_NewItem(self, 1);
	if (!timer_list_pix) {
		TSMILTimingTree_Finalize(&self->fTree);
		TSMILTimingValueDB_Finalize(&self->fTimingValueDB);
		return slim_false;
	}
	self->fTimerList = timer_list_pix;
	self->fNextTimer = slim_pix_nil;

	active_list_pix = TSMILTimingManager_NewItem(self, 1);
	if (!active_list_pix) {
		TSMILTimingTree_Finalize(&self->fTree);
		TSMILTimingValueDB_Finalize(&self->fTimingValueDB);
		return slim_false;
	}
	self->fActivatedItemList = active_list_pix;

	return slim_true;
}


void
TSMILTimingManager_Finalize(TSMILTimingManager *self)
{
	TSMILTimingValueDB_Finalize(&self->fTimingValueDB);
	TSMILTimingTree_Finalize(&self->fTree);

	self->fContentString = slim_nil;
	self->fTimingItemList = slim_pix_nil;
	self->fTimerList = slim_pix_nil;
	self->fActivatedItemList = slim_pix_nil;
	self->fNextTimer = slim_pix_nil;
}


static slim_pix
TSMILTimingManager_AppendPixList(TSMILTimingManager *self, slim_pix in_root_pix, slim_pix in_content_pix)
{
	slim_pix entry_pix;
	slim_pix *entry;

	entry_pix = TSMILTimingManager_NewItem(self, sizeof(slim_pix));
	if (!entry_pix)
		return slim_pix_nil;
	entry = TSMILTimingManager_LocateItem(self, entry_pix);
	*entry = in_content_pix;
	TSMILTimingManager_UnlocateItem(self, entry_pix);
	TSMILTimingManager_ChainChildLast(self, in_root_pix, entry_pix);

	return entry_pix;	
}

static slim_bool
TSMILTimingManager_ActivatedList_Append(TSMILTimingManager *self, slim_pix in_item_pix, TSMILTimingItem *in_item)
{
	slim_pix res_pix;

	SLIM_ASSERT(!in_item->fActiveListEntry);
	res_pix = TSMILTimingManager_AppendPixList(self, self->fActivatedItemList, in_item_pix);
	in_item->fActiveListEntry = res_pix;
	return res_pix ? slim_true : slim_false;
}

static void
TSMILTimingManager_ActivatedList_Remove(TSMILTimingManager *self, TSMILTimingItem *in_item)
{
	SLIM_ASSERT(in_item->fActiveListEntry);
	TSMILTimingManager_RemoveItem(self, in_item->fActiveListEntry);
	in_item->fActiveListEntry = slim_pix_nil;
}

static slim_bool
TSMILTimingManager_HandleBeginCond(TSMILTimingManager *self, slim_pix in_item_pix, slim_pix in_cond_pix)
{
	TSMILTimingItem *item;
	TSMILTimingCondition *cond;
	slim_int type;
	TSMILTimingCondition_Offset *cond_off;
	slim_pix timer_pix;
	slim_bool res;
	slim_int base_time;

	item = TSMILTimingManager_LocateItem(self, in_item_pix);
	base_time = TSMILTimingItem_BaseTime(item);
	TSMILTimingManager_UnlocateItem(self, in_item_pix);

	cond = TSMILTimingManager_LockItem(self, in_cond_pix);
	type = TSMILTimingCondition_Type(cond);
	switch (type) {
	case SLIM_SMIL_TIMING_CONDITION_OFFSET:
		cond_off = (TSMILTimingCondition_Offset *)cond;
		timer_pix = TSMILTimingManager_RegisterAbsTimer(self, SLIM_SMIL_TIMING_TIMER_OFFSET_BEGIN, cond_off->fOffset + base_time, in_item_pix, in_cond_pix);
		res = timer_pix ? slim_true : slim_false;
		break;
	case SLIM_SMIL_TIMING_CONDITION_INDEFINITE:
		/* do nothing */
		res = slim_true;
		break;
	case SLIM_SMIL_TIMING_CONDITION_EVENT:
		res = TSMILTimingManager_RegisterEventListener(self, in_item_pix, in_cond_pix);
		break;
	case SLIM_SMIL_TIMING_CONDITION_SYNCBASE:
		res = TSMILTimingManager_RegisterSyncbaseListener(self, in_item_pix, in_cond_pix);
		break;
	case SLIM_SMIL_TIMING_CONDITION_REPEAT:
		res = TSMILTimingManager_RegisterRepeatListener(self, in_item_pix, in_cond_pix);
		break;
	case SLIM_SMIL_TIMING_CONDITION_ACCESSKEY:
		res = TSMILTimingManager_RegisterAccesskeyListener(self, in_item_pix, in_cond_pix);
		break;
	case SLIM_SMIL_TIMING_CONDITION_WALLCLOCK:
		/* not supported, ignore */
		res = slim_true;
		break;
	default:
		SLIM_ASSERT(slim_false);
		res = slim_false;
		break;
	}

	TSMILTimingManager_UnlockItem(self, in_cond_pix);
	return res;
}


static void
TSMILTimingItem_UpdateFirstEndCond(TSMILTimingItem *self, TSMILTimingManager *in_manager, slim_pix in_cond_pix, slim_int in_expire_time)
{
	slim_pix first_cond_pix;
	TSMILTimingCondition *first_cond;
	slim_int res;

	first_cond_pix = TSMILTimingItem_FirstEndCondition(self);
	if (!first_cond_pix) {
		TSMILTimingItem_SetFirstEndCondition(self, in_cond_pix);
		return;
	}

	first_cond = TSMILTimingManager_LocateItem(in_manager, first_cond_pix);
	res = TSMILTimingCondition_ResolvedTime(first_cond);
	if (in_expire_time < res) {
		TSMILTimingManager_RemoveTimer(in_manager, TSMILTimingCondition_TimerPix(first_cond));
		TSMILTimingCondition_SetTimerPix(first_cond, slim_pix_nil);
		TSMILTimingItem_SetFirstEndCondition(self, in_cond_pix);
	}
	TSMILTimingManager_UnlocateItem(in_manager, first_cond_pix);
}

static void
TSMILTimingItem_SetNextFirstEndCond(TSMILTimingItem *self, TSMILTimingManager *in_manager)
{
	slim_pix next_cond_pix;
	TSMILTimingCondition *next_cond;

	if (!TSMILTimingItem_FirstEndCondition(self))
		return;

	next_cond_pix = TSMILTimingManager_NextItem(in_manager, TSMILTimingItem_FirstEndCondition(self));

	if (!next_cond_pix) {
		TSMILTimingItem_SetFirstEndCondition(self, slim_pix_nil);
		return;
	}

	next_cond = TSMILTimingManager_LocateItem(in_manager, next_cond_pix);
	if (TSMILTimingCondition_IsOffset(next_cond))
		TSMILTimingItem_SetFirstEndCondition(self, next_cond_pix);
	else
		TSMILTimingItem_SetFirstEndCondition(self, slim_pix_nil);
	TSMILTimingManager_UnlocateItem(in_manager, next_cond_pix);
}


static slim_bool
TSMILTimingManager_HandleEndCond(TSMILTimingManager *self, slim_pix in_item_pix, slim_pix in_cond_pix)
{
	TSMILTimingItem *item;
	TSMILTimingCondition *cond;
	slim_int type;
	slim_pix timer_pix;
	slim_bool res;
	slim_int expire_time;

	cond = TSMILTimingManager_LockItem(self, in_cond_pix);
	type = TSMILTimingCondition_Type(cond);
	switch (type) {
	case SLIM_SMIL_TIMING_CONDITION_OFFSET:
		res = slim_true;
		expire_time = TSMILTimingCondition_ResolvedTime(cond);
		timer_pix = TSMILTimingManager_RegisterAbsTimer(self, SLIM_SMIL_TIMING_TIMER_OFFSET_END, expire_time, in_item_pix, in_cond_pix);
		if (slim_pix_nil == timer_pix) {
			TSMILTimingManager_UnlockItem(self, in_cond_pix);
			return slim_false;
		}
		TSMILTimingCondition_SetResolvedTime(cond, expire_time);

		item = TSMILTimingManager_LocateItem(self, in_item_pix);
		TSMILTimingItem_UpdateFirstEndCond(item, self, in_cond_pix, expire_time);
		TSMILTimingManager_UnlocateItem(self, in_item_pix);
		break;
	case SLIM_SMIL_TIMING_CONDITION_INDEFINITE:
		/* do nothing */
		res = slim_true;
		break;
	case SLIM_SMIL_TIMING_CONDITION_EVENT:
		res = TSMILTimingManager_RegisterEventListener(self, in_item_pix, in_cond_pix);
		break;
	case SLIM_SMIL_TIMING_CONDITION_SYNCBASE:
		res = TSMILTimingManager_RegisterSyncbaseListener(self, in_item_pix, in_cond_pix);
		break;
	case SLIM_SMIL_TIMING_CONDITION_REPEAT:
		res = TSMILTimingManager_RegisterRepeatListener(self, in_item_pix, in_cond_pix);
		break;
	case SLIM_SMIL_TIMING_CONDITION_ACCESSKEY:
		res = TSMILTimingManager_RegisterAccesskeyListener(self, in_item_pix, in_cond_pix);
		break;
	case SLIM_SMIL_TIMING_CONDITION_WALLCLOCK:
		/* not supported, ignore */
		res = slim_true;
		break;
	default:
		SLIM_ASSERT(slim_false);
		res = slim_false;
		break;
	}

	TSMILTimingManager_UnlockItem(self, in_cond_pix);

	return res;
}

static slim_bool
TSMILTimingManager_HandleDurAttr(TSMILTimingManager *self, slim_pix in_item_pix, slim_int in_begun_time)
{
	TSMILTimingItem *item;
	slim_int dur;
	slim_pix timer_pix;

	item = TSMILTimingManager_LockItem(self, in_item_pix);

	if (!TSMILTimingItem_IsDurDefined(item)) {
		/* do nothing */
		TSMILTimingManager_UnlockItem(self, in_item_pix);
		return slim_true;
	}

	SLIM_ASSERT(TSMILTimingItem_IsDurDefined(item));
	dur = TSMILTimingItem_DurLength(item);
	SLIM_ASSERT(dur >= 0);
	timer_pix = TSMILTimingManager_RegisterDurTimer(self, SLIM_SMIL_TIMING_TIMER_DUR, dur, in_begun_time, in_item_pix);
	TSMILTimingItem_SetDurTimerPix(item, timer_pix);
	TSMILTimingManager_UnlockItem(self, in_item_pix);
	if (!timer_pix)
		return slim_false;
	return slim_true;
}

static slim_bool
TSMILTimingManager_HandleRepeatDurAttr(TSMILTimingManager *self, slim_pix in_item_pix, slim_int in_begun_time)
{
	TSMILTimingItem *item;
	slim_int repeat_dur;
	slim_pix timer_pix;

	item = TSMILTimingManager_LockItem(self, in_item_pix);

	if (!TSMILTimingItem_IsRepeatDurDefined(item)) {
		/* do nothing */
		TSMILTimingManager_UnlockItem(self, in_item_pix);
		return slim_true;
	}

	SLIM_ASSERT(TSMILTimingItem_IsRepeatDurDefined(item));
	repeat_dur = TSMILTimingItem_RepeatDurLength(item);
	SLIM_ASSERT(repeat_dur >= 0);
	timer_pix = TSMILTimingManager_RegisterDurTimer(self, SLIM_SMIL_TIMING_TIMER_REPEATDUR, repeat_dur, in_begun_time, in_item_pix);
	TSMILTimingItem_SetRepeatDurTimerPix(item, timer_pix);
	TSMILTimingManager_UnlockItem(self, in_item_pix);
	if (!timer_pix)
		return slim_false;
	return slim_true;
}

static void
TSMILTimingItem_DecrRestRepeatCounts(TSMILTimingItem *self)
{
	slim_fixed_point count;

	if (!TSMILTimingItem_IsRepeatCountDefined(self))
		return;

	count = TSMILTimingItem_RestRepeatCounts(self);
	SLIM_ASSERT(count > 0);
	if (count < SLIM_FIXED_POINT(1, 1))
		TSMILTimingItem_SetRestRepeatCounts(self, 0);
	else
		TSMILTimingItem_SetRestRepeatCounts(self, count - SLIM_FIXED_POINT(1, 1));
}

static slim_bool
TSMILTimingManager_HandlePartialDur(TSMILTimingManager *self, slim_pix in_item_pix, slim_fixed_point in_percent, slim_int in_begun_time)
{
	TSMILTimingItem *item;
	slim_int dur;
	slim_int partial_dur;
	slim_pix timer_pix;

	SLIM_ASSERT(in_percent > 0);
	SLIM_ASSERT(in_percent < SLIM_FIXED_POINT(1, 1));

	item = TSMILTimingManager_LockItem(self, in_item_pix);
	SLIM_ASSERT(TSMILTimingItem_IsDurDefined(item));
	dur = TSMILTimingItem_DurLength(item);
	/* TODO: check overflow */
	partial_dur = SLIM_FIXED_POINT_INT(SLIM_FIXED_POINT_IMUL(dur, in_percent));

	SLIM_ASSERT(partial_dur > 0);
	timer_pix = TSMILTimingManager_RegisterDurTimer(self, SLIM_SMIL_TIMING_TIMER_PARTIALDUR, partial_dur, in_begun_time, in_item_pix);
	TSMILTimingItem_SetPartialDurTimerPix(item, timer_pix);
	TSMILTimingManager_UnlockItem(self, in_item_pix);
	if (!timer_pix)
		return slim_false;
	return slim_true;
}

static void
TSMILTimingItem_TidyNonOffsetTimers(TSMILTimingItem *self, TSMILTimingManager *in_manager)
{
	if (TSMILTimingItem_DurTimerPix(self)) {
		TSMILTimingManager_RemoveTimer(in_manager, TSMILTimingItem_DurTimerPix(self));
		TSMILTimingItem_SetDurTimerPix(self, slim_pix_nil);
	}

	if (TSMILTimingItem_RepeatDurTimerPix(self)) {
		TSMILTimingManager_RemoveTimer(in_manager, TSMILTimingItem_RepeatDurTimerPix(self));
		TSMILTimingItem_SetRepeatDurTimerPix(self, slim_pix_nil);
	}

	if (TSMILTimingItem_PartialDurTimerPix(self)) {
		TSMILTimingManager_RemoveTimer(in_manager, TSMILTimingItem_PartialDurTimerPix(self));
		TSMILTimingItem_SetPartialDurTimerPix(self, slim_pix_nil);
	}

	/* todo: min, max */

}

static slim_bool
TSMILTimingManager_ActivateItem(TSMILTimingManager *self, slim_pix in_item_pix, TSMILTimingItem *in_item, slim_int in_expired_time)
{
	/* dur */
	if (!TSMILTimingManager_HandleDurAttr(self, in_item_pix, TSMILTimingItem_BegunTime(in_item)))
		goto error;

	/* repeatDur */
	if (!TSMILTimingManager_HandleRepeatDurAttr(self, in_item_pix, TSMILTimingItem_BegunTime(in_item)))
		goto error;

	/* repeatCount */
	if (TSMILTimingItem_IsRepeatCountDefined(in_item) && TSMILTimingItem_RestRepeatCounts(in_item) > 0) {
		slim_fixed_point rest_rep;
		rest_rep = TSMILTimingItem_RestRepeatCounts(in_item);
		if (rest_rep < SLIM_FIXED_POINT(1, 1)) {
			if (!TSMILTimingManager_HandlePartialDur(self, in_item_pix, rest_rep, in_expired_time)) {
				goto error;
			}
		}
		TSMILTimingItem_DecrRestRepeatCounts(in_item);
	}

	/* todo: min, max */

	if (!in_item->fActiveListEntry) {
		if (!TSMILTimingManager_ActivatedList_Append(self, in_item_pix, in_item))
			goto error;
	} else {
		SLIM_ASSERT(TSMILTimingItem_IsStatePostActive(in_item) || TSMILTimingItem_IsStateActive(in_item));
		TSMILTimingManager_ActivatedList_Remove(self, in_item);
		if (!TSMILTimingManager_ActivatedList_Append(self, in_item_pix, in_item))
			goto error;
	}
	TSMILTimingItem_SetStateActive(in_item);
	TSMILTimingItem_SetTransFlag(in_item, SLIM_SMIL_TIMING_FLAG_TRANS_ACTIVATED);
	TSMILTimingItem_SetFillState(in_item, SLIM_SMIL_TIMING_FILL_STATE_UNDEFINED);
	TSMILTimingItem_SetEndedTime(in_item, SLIM_INT_MAX);

	return slim_true;

 error:
	TSMILTimingItem_TidyNonOffsetTimers(in_item, self);
	TSMILTimingManager_TidyConditions(self, in_item);
	return slim_false;
}

static void
TSMILTimingManager_HandleFillAttr(TSMILTimingManager *self, TSMILTimingItem *in_item)
{
	if (TSMILTimingItem_Fill(in_item) == SLIM_SMIL_TIMING_FILL_REMOVE)
		TSMILTimingItem_SetFillState(in_item, SLIM_SMIL_TIMING_FILL_STATE_REMOVED);
	else if (TSMILTimingItem_Fill(in_item) == SLIM_SMIL_TIMING_FILL_FREEZE)
		TSMILTimingItem_SetFillState(in_item, SLIM_SMIL_TIMING_FILL_STATE_FROZEN);
	else {
		TSMILTimingItem_SetFillState(in_item, SLIM_SMIL_TIMING_FILL_STATE_UNDEFINED);
		SLIM_ASSERT(slim_false);
	}
}

static void
TSMILTimingManager_UpdateItemState(TSMILTimingManager *self, slim_pix in_item_pix, slim_int in_doc_time)
{
	TSMILTimingItem *item;
	slim_int dur_len;
	slim_int dur_prog;
	slim_int past_dur;
	slim_int part_dur;

	item = TSMILTimingManager_LockItem(self, in_item_pix);

	if (TSMILTimingItem_IsStateStartup(item) || TSMILTimingItem_IsStateWaitingBegin(item) || TSMILTimingItem_IsStateError(item)) {
		TSMILTimingItem_SetCurrentDurProgress(item, 0);
		TSMILTimingManager_UnlockItem(self, in_item_pix);
		return;
	}

	if (!TSMILTimingItem_IsDurDefined(item)) {
		TSMILTimingItem_SetCurrentDurProgress(item, 0);
		TSMILTimingManager_UnlockItem(self, in_item_pix);
		return;
	}

	SLIM_ASSERT(TSMILTimingItem_IsDurDefined(item));
	dur_len = TSMILTimingItem_DurLength(item);
	if (dur_len <= 0) {
		TSMILTimingItem_SetCurrentDurProgress(item, SLIM_SMIL_TIMING_PROG_MAX);
		TSMILTimingManager_UnlockItem(self, in_item_pix);
		return;
	}

	SLIM_ASSERT(dur_len > 0);
	if (TSMILTimingItem_IsStatePostActive(item)) {
		SLIM_ASSERT(TSMILTimingItem_EndedTime(item) < SLIM_INT_MAX);
		past_dur = TSMILTimingItem_EndedTime(item) - TSMILTimingItem_BegunTime(item);
		if (past_dur > 0 && 0 == past_dur % dur_len)
			part_dur = dur_len;
		else if (past_dur < 0)
			part_dur = 0;
		else
			part_dur = past_dur % dur_len;
	} else {
		past_dur = in_doc_time - TSMILTimingItem_BegunTime(item);
		SLIM_ASSERT(past_dur >= 0);
		part_dur = past_dur % dur_len;
	}
	SLIM_ASSERT(0 <= part_dur && part_dur <= dur_len);
	if (part_dur > (SLIM_INT_MAX / SLIM_SMIL_TIMING_PROG_MAX)) {
		dur_prog = SLIM_SMIL_TIMING_PROG_MAX * (part_dur / dur_len);
	} else {
		dur_prog = (SLIM_SMIL_TIMING_PROG_MAX * part_dur) / dur_len;
	}

	SLIM_ASSERT(dur_prog >= 0 && dur_prog <= SLIM_SMIL_TIMING_PROG_MAX);
	TSMILTimingItem_SetCurrentDurProgress(item, dur_prog);
	TSMILTimingManager_UnlockItem(self, in_item_pix);			
}

static slim_bool
TSMILTimingManager_DeactivateItem(TSMILTimingManager *self, slim_pix in_item_pix, TSMILTimingItem *in_item, slim_int in_expired_time)
{
	SLIM_ASSERT(in_item->fActiveListEntry);
	SLIM_ASSERT(TSMILTimingItem_IsStateActive(in_item));

	TSMILTimingItem_TidyNonOffsetTimers(in_item, self);
	TSMILTimingManager_TidyConditions(self, in_item);
	TSMILTimingItem_SetStatePostActive(in_item);
	TSMILTimingItem_SetTransFlag(in_item, SLIM_SMIL_TIMING_FLAG_TRANS_DEACTIVATED);
	TSMILTimingItem_SetEndedTime(in_item, in_expired_time);
	TSMILTimingManager_HandleFillAttr(self, in_item);

	TSMILTimingManager_UpdateItemState(self, in_item_pix, in_expired_time);

	return slim_true;
}

static void
TSMILTimingItem_ResetRestRepeatCounts(TSMILTimingItem *self)
{
	if (TSMILTimingItem_IsRepeatCountDefined(self))
		TSMILTimingItem_SetRestRepeatCounts(self, TSMILTimingItem_RepeatCountIteration(self));
	else if (TSMILTimingItem_IsRepeatCountIndefinite(self))
		TSMILTimingItem_SetRestRepeatCounts(self, SLIM_INT_MAX);
}



static slim_bool
TSMILTimingManager_RestartItem(TSMILTimingManager *self, slim_pix in_item_pix, TSMILTimingItem *in_item, slim_pix in_cond_pix, slim_int in_expired_time)
{
	TSMILTimingCondition *cond;

	/* SLIM_DP(("restart")); */

	TSMILTimingItem_TidyNonOffsetTimers(in_item, self);
	TSMILTimingItem_ResetRestRepeatCounts(in_item);

	if (in_cond_pix) {
		cond = TSMILTimingManager_LocateItem(self, in_cond_pix);
		SLIM_ASSERT(cond->uObject.fLastMatchedTime != in_expired_time);
		cond->uObject.fLastMatchedTime = in_expired_time;
		TSMILTimingManager_UnlocateItem(self, in_cond_pix);
	}

	if (!TSMILTimingManager_ActivateItem(self, in_item_pix, in_item, in_expired_time)) {
		TSMILTimingItem_SetStateError(in_item);
		return slim_false;
	}
	SLIM_ASSERT(TSMILTimingItem_IsStateActive(in_item));
	TSMILTimingManager_UpdateItemState(self, in_item_pix, in_expired_time);

	return TSMILTimingManager_NotifySyncbase(self, in_item_pix, SLIM_SMIL_TIMING_REF_TYPE_BEGIN, in_expired_time);
}

static slim_bool
TSMILTimingManager_IsInInvalidCycle(TSMILTimingManager *self, TSMILTimingItem *in_item, slim_pix in_cond_pix, slim_int in_expired_time)
{
	TSMILTimingCondition *cond;

	cond = TSMILTimingManager_LocateItem(self, in_cond_pix);
	if (cond->uObject.fLastMatchedTime == in_expired_time) {
		TSMILTimingManager_UnlocateItem(self, in_cond_pix);
		return slim_true;
	}

	TSMILTimingManager_UnlocateItem(self, in_cond_pix);
	return slim_false;
}


static slim_bool
TSMILTimingManager_ExpireBegin(TSMILTimingManager *self, slim_pix in_item_pix, slim_pix in_cond_pix, slim_int in_expired_time, slim_int in_doc_time)
{
	TSMILTimingItem *item;
	TSMILTimingCondition *cond;
	slim_bool res;

	/* SLIM_DP(("%0x: ExpireBegin at %d, checked %d", in_item_pix, in_expired_time, in_doc_time)); */

	item = TSMILTimingManager_LockItem(self, in_item_pix);

	if (TSMILTimingItem_IsStateStartup(item) || TSMILTimingItem_IsStateWaitingBegin(item)) {
		TSMILTimingItem_SetBegunTime(item, in_expired_time);
		if (in_cond_pix) {
			cond = TSMILTimingManager_LocateItem(self, in_cond_pix);
			SLIM_ASSERT(cond->uObject.fLastMatchedTime == SLIM_INT_MAX);
			cond->uObject.fLastMatchedTime = in_expired_time;
			TSMILTimingManager_UnlocateItem(self, in_cond_pix);
		}

		if (!TSMILTimingManager_ActivateItem(self, in_item_pix, item, in_doc_time)) {
			TSMILTimingItem_SetStateError(item);
			TSMILTimingManager_UnlockItem(self, in_item_pix);
			return slim_false;
		}
		SLIM_ASSERT(TSMILTimingItem_IsStateActive(item));
		TSMILTimingManager_UpdateItemState(self, in_item_pix, in_doc_time);
		if (!TSMILTimingManager_NotifySyncbase(self, in_item_pix, SLIM_SMIL_TIMING_REF_TYPE_BEGIN, in_expired_time)) {
			TSMILTimingItem_SetStateError(item);
			TSMILTimingManager_UnlockItem(self, in_item_pix);
			return slim_false;
		}

		TSMILTimingManager_UnlockItem(self, in_item_pix);

		return slim_true;
	}

	SLIM_ASSERT(TSMILTimingItem_IsStateActive(item) || TSMILTimingItem_IsStatePostActive(item));

	if (!TSMILTimingItem_IsRestartable(item)) {
		/* SLIM_DP(("could not restart")); */
		TSMILTimingManager_UnlockItem(self, in_item_pix);
		return slim_true;
	}

	if (in_cond_pix) {
		if (TSMILTimingManager_IsInInvalidCycle(self, item, in_cond_pix, in_expired_time)) {
			SLIM_DP(("invalid cycle dependency detected"));
			TSMILTimingManager_UnlockItem(self, in_item_pix);
			return slim_true;
		}
	}

	TSMILTimingItem_SetBegunTime(item, in_expired_time);
	res = TSMILTimingManager_RestartItem(self, in_item_pix, item, in_cond_pix, in_doc_time);
	TSMILTimingManager_UnlockItem(self, in_item_pix);

	return res;
}

static slim_bool
TSMILTimingManager_ExpireEnd(TSMILTimingManager *self, slim_pix in_item_pix, slim_pix in_cond_pix, slim_int in_expired_time, slim_int in_doc_time)
{
	TSMILTimingItem *item;

	/* SLIM_DP(("ExpireEnd at %d, checked %d", in_expired_time, in_doc_time)); */

	item = TSMILTimingManager_LockItem(self, in_item_pix);
#ifdef SLIM_CONFIG_DEBUG
	if (in_cond_pix && TSMILTimingItem_FirstEndCondition(item)) {
		TSMILTimingCondition *cond;
		cond = TSMILTimingManager_LocateItem(self, in_cond_pix);
		if (TSMILTimingCondition_IsOffset(cond)) {
			SLIM_ASSERT(in_cond_pix == TSMILTimingItem_FirstEndCondition(item));
		}
		TSMILTimingManager_UnlocateItem(self, in_cond_pix);
	}
#endif

	if (!TSMILTimingItem_IsStateActive(item)) {
		TSMILTimingItem_SetNextFirstEndCond(item, self);
		TSMILTimingManager_UnlockItem(self, in_item_pix);
		SLIM_DP(("end ignored"));
		return slim_true;
	}

	SLIM_ASSERT(item->fActiveListEntry);
	if (!TSMILTimingManager_DeactivateItem(self, in_item_pix, item, in_expired_time)) {
		TSMILTimingItem_SetStateError(item);
		TSMILTimingManager_UnlockItem(self, in_item_pix);
		return slim_false;
	}
	TSMILTimingItem_SetNextFirstEndCond(item, self);
	TSMILTimingManager_UnlockItem(self, in_item_pix);

	return TSMILTimingManager_NotifySyncbase(self, in_item_pix, SLIM_SMIL_TIMING_REF_TYPE_END, in_expired_time);
}

static slim_bool
TSMILTimingItem_NeedRepeat(TSMILTimingItem *self)
{
	if (TSMILTimingItem_IsRepeatCountImplicit(self) && TSMILTimingItem_IsRepeatDurImplicit(self))
		return slim_false;

	if (!TSMILTimingItem_IsRepeatCountImplicit(self) && TSMILTimingItem_RestRepeatCounts(self) <= 0)
		return slim_false;

	if (TSMILTimingItem_IsRepeatDurDefined(self) && TSMILTimingItem_RepeatDurTimerPix(self) == slim_pix_nil)
		return slim_false;

	return slim_true;
}

static slim_bool
TSMILTimingManager_ExpireDur(TSMILTimingManager *self, slim_pix in_item_pix, slim_int in_resolved_time, slim_int in_expired_time)
{
	TSMILTimingItem *item;
	slim_bool res;

	/* SLIM_DP(("%0x: ExpireDur at %d, checked %d", in_item_pix, in_resolved_time, in_expired_time)); */

	item = TSMILTimingManager_LockItem(self, in_item_pix);
	SLIM_ASSERT(TSMILTimingItem_IsStateActive(item));
	SLIM_ASSERT(TSMILTimingItem_DurTimerPix(item));
	SLIM_ASSERT(item->fActiveListEntry);
	TSMILTimingManager_RemoveTimer(self, TSMILTimingItem_DurTimerPix(item));
	TSMILTimingItem_SetDurTimerPix(item, slim_pix_nil);

	if (TSMILTimingItem_IsRepeatCountImplicit(item) && TSMILTimingItem_IsRepeatDurImplicit(item)) {
		if (!TSMILTimingManager_DeactivateItem(self, in_item_pix, item, in_resolved_time)) {
			TSMILTimingItem_SetStateError(item);
			TSMILTimingManager_UnlockItem(self, in_item_pix);
			return slim_false;
		}
		TSMILTimingManager_UnlockItem(self, in_item_pix);
		return TSMILTimingManager_NotifySyncbase(self, in_item_pix, SLIM_SMIL_TIMING_REF_TYPE_END, in_expired_time);
	}

	/* repeatDur, repeatCount */
	if (!TSMILTimingItem_NeedRepeat(item)) {
		if (!TSMILTimingManager_DeactivateItem(self, in_item_pix, item, in_resolved_time)) {
			TSMILTimingItem_SetStateError(item);
			TSMILTimingManager_UnlockItem(self, in_item_pix);
			return slim_false;
		}
		TSMILTimingManager_UnlockItem(self, in_item_pix);

		return TSMILTimingManager_NotifySyncbase(self, in_item_pix, SLIM_SMIL_TIMING_REF_TYPE_END, in_expired_time);
	}

	res = TSMILTimingManager_HandleDurAttr(self, in_item_pix, in_resolved_time);
	if (TSMILTimingItem_IsRepeatCountDefined(item)) {
		slim_fixed_point rest_rep;
		rest_rep = TSMILTimingItem_RestRepeatCounts(item);
		if (rest_rep > 0) {
			if (rest_rep < SLIM_FIXED_POINT(1, 1)) {
				res = TSMILTimingManager_HandlePartialDur(self, in_item_pix, rest_rep, in_resolved_time);
			}
			TSMILTimingItem_DecrRestRepeatCounts(item);
		}
	}

	{
		slim_int cur_rep;
		cur_rep = TSMILTimingItem_CurrentRepeat(item);
		TSMILTimingItem_SetCurrentRepeat(item, cur_rep + 1);
	}
	TSMILTimingManager_UnlockItem(self, in_item_pix);

	res = res & TSMILTimingManager_NotifyRepeat(self, in_item_pix, TSMILTimingItem_CurrentRepeat(item), in_resolved_time);

	return res;
}


static slim_bool
TSMILTimingManager_ExpireRepeatDur(TSMILTimingManager *self, slim_pix in_item_pix, slim_int in_resolved_time, slim_int in_expired_time)
{
	TSMILTimingItem *item;

	/* SLIM_DP(("ExpireRepeatDur at %d, checked %d", in_resolved_time, in_expired_time)); */

	item = TSMILTimingManager_LockItem(self, in_item_pix);
	SLIM_ASSERT(TSMILTimingItem_IsStateActive(item));
	SLIM_ASSERT(TSMILTimingItem_RepeatDurTimerPix(item));
	TSMILTimingManager_RemoveTimer(self, TSMILTimingItem_RepeatDurTimerPix(item));
	TSMILTimingItem_SetRepeatDurTimerPix(item, slim_pix_nil);
	if (!TSMILTimingManager_DeactivateItem(self, in_item_pix, item, in_resolved_time)) {
		TSMILTimingItem_SetStateError(item);
		TSMILTimingManager_UnlockItem(self, in_item_pix);
		return slim_false;
	}
	TSMILTimingManager_UnlockItem(self, in_item_pix);

	return TSMILTimingManager_NotifySyncbase(self, in_item_pix, SLIM_SMIL_TIMING_REF_TYPE_END, in_expired_time);
}

static slim_bool
TSMILTimingManager_ExpirePartialDur(TSMILTimingManager *self, slim_pix in_item_pix, slim_int in_resolved_time, slim_int in_expired_time)
{
	TSMILTimingItem *item;

	/* SLIM_DP(("ExpirePartialDur at %d, checked %d", in_resolved_time, in_expired_time)); */

	item = TSMILTimingManager_LockItem(self, in_item_pix);
	SLIM_ASSERT(TSMILTimingItem_IsStateActive(item));
	SLIM_ASSERT(TSMILTimingItem_PartialDurTimerPix(item));
	TSMILTimingManager_RemoveTimer(self, TSMILTimingItem_PartialDurTimerPix(item));
	TSMILTimingItem_SetPartialDurTimerPix(item, slim_pix_nil);
	if (!TSMILTimingManager_DeactivateItem(self, in_item_pix, item, in_resolved_time)) {
		TSMILTimingItem_SetStateError(item);
		TSMILTimingManager_UnlockItem(self, in_item_pix);
		return slim_false;
	}
	TSMILTimingManager_UnlockItem(self, in_item_pix);

	return slim_true;
}

static slim_bool
TSMILTimingManager_ExpireTimer(TSMILTimingManager *self, slim_int in_type, slim_pix in_item_pix, slim_pix in_cond_pix, slim_int in_expired_time, slim_int in_doc_time)
{
	slim_bool res;

	switch (in_type) {
	case SLIM_SMIL_TIMING_TIMER_OFFSET_BEGIN:
		res = TSMILTimingManager_ExpireBegin(self, in_item_pix, in_cond_pix, in_expired_time, in_doc_time);
		break;
	case SLIM_SMIL_TIMING_TIMER_OFFSET_END:
		res = TSMILTimingManager_ExpireEnd(self, in_item_pix, in_cond_pix, in_expired_time, in_doc_time);
		break;
	case SLIM_SMIL_TIMING_TIMER_DUR:
		res = TSMILTimingManager_ExpireDur(self, in_item_pix, in_expired_time, in_doc_time);
		break;
	case SLIM_SMIL_TIMING_TIMER_REPEATDUR:
		res = TSMILTimingManager_ExpireRepeatDur(self, in_item_pix, in_expired_time, in_doc_time);
		break;
	case SLIM_SMIL_TIMING_TIMER_PARTIALDUR:
		res = TSMILTimingManager_ExpirePartialDur(self, in_item_pix, in_expired_time, in_doc_time);
		break;
	case SLIM_SMIL_TIMING_TIMER_MIN:
	case SLIM_SMIL_TIMING_TIMER_MAX:
		/* todo: impl */
		res = slim_false;
		break;
	case SLIM_SMIL_TIMING_TIMER_SYNCBASE_BEGIN:
	case SLIM_SMIL_TIMING_TIMER_EVENT_BEGIN:
		res = TSMILTimingManager_ExpireBegin(self, in_item_pix, in_cond_pix, in_expired_time, in_doc_time);
		break;
	case SLIM_SMIL_TIMING_TIMER_SYNCBASE_END:
	case SLIM_SMIL_TIMING_TIMER_EVENT_END:
		res = TSMILTimingManager_ExpireEnd(self, in_item_pix, in_cond_pix, in_expired_time, in_doc_time);
		break;
	default:
		SLIM_ASSERT(slim_false);
		res = slim_false;
		break;
	}

	return res;
}

static void
TSMILTimingManager_UpdateActiveItemState(TSMILTimingManager *self, slim_int in_doc_time)
{
	slim_pix *item_pix;
	slim_pix entry_pix;

	SLIM_ASSERT(self->fActivatedItemList);
	entry_pix = TSMILTimingManager_FirstChild(self, self->fActivatedItemList);
	if (!entry_pix) {
		return;
	}

	/* todo: max stay time ? */
	while (entry_pix) {
		TSMILTimingItem* item;
		item_pix = TSMILTimingManager_LockItem(self, entry_pix);

		item = TSMILTimingManager_LocateItem(self, *item_pix);
		TSMILTimingItem_ClearTransFlag(item, SLIM_SMIL_TIMING_FLAG_TRANS_MASK);
		TSMILTimingManager_UnlocateItem(self, *item_pix);

		TSMILTimingManager_UpdateItemState(self, *item_pix, in_doc_time);
		TSMILTimingManager_UnlockItem(self, entry_pix);
		entry_pix = TSMILTimingManager_NextItem(self, entry_pix);
	}
	return;
}

slim_bool
TSMILTimingManager_HasActiveItem(TSMILTimingManager *self)
{
#if 1
	TSMILTimingItem *item;
	slim_pix ent_pix;
	slim_pix item_pix;

	SLIM_ASSERT(self->fActivatedItemList);
	ent_pix = TSMILTimingManager_FirstActiveEntry(self);
	while (ent_pix) {
		item_pix = TSMILTimingManager_PeekActiveItemPix(self, ent_pix);
		item = TSMILTimingManager_LocateItem(self, item_pix);
		if (TSMILTimingItem_IsStateActive(item)) {
			TSMILTimingManager_UnlocateItem(self, item_pix);
			return slim_true;
		}
		TSMILTimingManager_UnlocateItem(self, item_pix);
		ent_pix = TSMILTimingManager_NextActiveEntry(self, ent_pix);
	}
	return slim_false;
#else
	SLIM_ASSERT(self->fActivatedItemList);
	if (TSMILTimingManager_FirstChild(self, self->fActivatedItemList))
		return slim_true;
	return slim_false;
#endif
}

slim_int
TSMILTimingManager_Update(TSMILTimingManager *self, slim_int in_doc_time)
{
	slim_pix timer_pix;
	TSMILTimingTimer *timer;
	slim_pix next_timer_pix;
	slim_int next_expire_time;
	slim_bool res;
	slim_int type;
	slim_pix item_pix;
	slim_pix cond_pix;
	slim_int expired_time;

	SLIM_ASSERT(self->fTimerList);

	TSMILTimingManager_UpdateActiveItemState(self, in_doc_time);

	if (!self->fNextTimer)
		return SLIM_INT_MAX;

	/* todo: max stay time ? */
	timer_pix = self->fNextTimer;
	while (slim_pix_nil != timer_pix) {
		timer = TSMILTimingManager_LockItem(self, timer_pix);
		if (in_doc_time - timer->fExpireTime < 0) {
			TSMILTimingManager_UnlockItem(self, timer_pix);
			next_expire_time = timer->fExpireTime;
			SLIM_ASSERT(next_expire_time > in_doc_time);
			if (TSMILTimingManager_HasActiveItem(self))
				return 0;
			return (next_expire_time - in_doc_time);
		}
		SLIM_ASSERT(in_doc_time - timer->fExpireTime >= 0);
		type = timer->fType;
		item_pix = timer->fTimingItem;
		cond_pix = timer->fTimingCondition;
		expired_time = timer->fExpireTime;
		TSMILTimingManager_UnlockItem(self, timer_pix);
		next_timer_pix = TSMILTimingManager_NextItem(self, timer_pix);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
		if (!next_timer_pix) {
			self->fNextTimer = slim_pix_nil;
		} else {
#endif
			self->fNextTimer = next_timer_pix;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
		}
#endif
		res = TSMILTimingManager_ExpireTimer(self, type, item_pix, cond_pix, expired_time, in_doc_time);
		timer_pix = self->fNextTimer;
	}

	self->fNextTimer = slim_pix_nil;
	if (TSMILTimingManager_HasActiveItem(self))
		return 0;
	return SLIM_INT_MAX;
}

static void
TSMILTimingManager_TidyValueList(TSMILTimingManager *self, slim_pix in_root_pix)
{
	slim_pix value_pix;
	TSMILTimingCondition *cond;

	if (!in_root_pix)
		return;

	value_pix = TSMILTimingManager_FirstChild(self, in_root_pix);
	while (value_pix) {
		cond = TSMILTimingManager_LockItem(self, value_pix);
		if (TSMILTimingCondition_TimerPix(cond)) {
			TSMILTimingManager_RemoveTimer(self, TSMILTimingCondition_TimerPix(cond));
			TSMILTimingCondition_SetTimerPix(cond, slim_pix_nil);
		}
		TSMILTimingCondition_Tidy(cond);
		TSMILTimingManager_UnlockItem(self, value_pix);
		value_pix = TSMILTimingManager_NextItem(self, value_pix);
	}
}

void
TSMILTimingManager_TidyTimingItem(TSMILTimingManager *self, TSMILTimingItem *in_item)
{
	in_item->fBeginValueList = slim_pix_nil;
	in_item->fEndValueList = slim_pix_nil;
	TSMILTimingItem_SetDurImplicit(in_item);
	TSMILTimingItem_SetRepeatDurImplicit(in_item);
	TSMILTimingItem_SetRepeatCountImplicit(in_item);
	TSMILTimingItem_SetMinImplicit(in_item);
	TSMILTimingItem_SetMaxImplicit(in_item);
	TSMILTimingItem_SetFill(in_item, SLIM_SMIL_TIMING_FILL_REMOVE);
	TSMILTimingItem_SetRestart(in_item, SLIM_SMIL_TIMING_RESTART_ALWAYS);

	TSMILTimingItem_SetUserData(in_item, slim_nil);

	TSMILTimingItem_SetStateStartup(in_item);
	TSMILTimingItem_SetFillState(in_item, SLIM_SMIL_TIMING_FILL_STATE_UNDEFINED);
	TSMILTimingItem_ClearTransFlag(in_item, SLIM_SMIL_TIMING_FLAG_TRANS_MASK);
	TSMILTimingItem_SetBaseTime(in_item, 0);
	TSMILTimingItem_SetBegunTime(in_item, SLIM_INT_MAX);
	TSMILTimingItem_SetEndedTime(in_item, SLIM_INT_MAX);

	TSMILTimingItem_SetDurTimerPix(in_item, slim_pix_nil);
	TSMILTimingItem_SetRepeatDurTimerPix(in_item, slim_pix_nil);
	TSMILTimingItem_SetMinTimerPix(in_item, slim_pix_nil);
	TSMILTimingItem_SetMaxTimerPix(in_item, slim_pix_nil);
	TSMILTimingItem_SetRestRepeatCounts(in_item, SLIM_FIXED_POINT(1, 1));
	TSMILTimingItem_SetPartialDurTimerPix(in_item, slim_pix_nil);

	TSMILTimingItem_SetFirstEndCondition(in_item, slim_pix_nil);

	TSMILTimingItem_SetCurrentRepeat(in_item, 0);
	TSMILTimingItem_SetCurrentDurProgress(in_item, 0);
}

static void
TSMILTimimgManager_ResetTimingItem(TSMILTimingManager *self, TSMILTimingItem *in_item)
{
	if (in_item->fBeginValueList)
		TSMILTimingManager_TidyValueList(self, in_item->fBeginValueList);
	if (in_item->fEndValueList)
		TSMILTimingManager_TidyValueList(self, in_item->fEndValueList);

	TSMILTimingItem_SetStateStartup(in_item);
	TSMILTimingItem_SetFillState(in_item, SLIM_SMIL_TIMING_FILL_STATE_UNDEFINED);
	TSMILTimingItem_SetBaseTime(in_item, 0);
	TSMILTimingItem_SetBegunTime(in_item, SLIM_INT_MAX);
	TSMILTimingItem_SetEndedTime(in_item, SLIM_INT_MAX);

	TSMILTimingItem_TidyNonOffsetTimers(in_item, self);
	TSMILTimingItem_SetRestRepeatCounts(in_item, SLIM_FIXED_POINT(1, 1));
	TSMILTimingItem_SetPartialDurTimerPix(in_item, slim_pix_nil);

	TSMILTimingItem_SetFirstEndCondition(in_item, slim_pix_nil);

	TSMILTimingItem_SetCurrentRepeat(in_item, 0);
	TSMILTimingItem_SetCurrentDurProgress(in_item, 0);

	if (in_item->fActiveListEntry)
		TSMILTimingManager_ActivatedList_Remove(self, in_item);
}

static void
TSMILTimingManager_RemoveDynamicTimers(TSMILTimingManager *self)
{
	slim_pix timer_pix;
	slim_pix next_timer_pix;
	slim_int type;

	SLIM_ASSERT(self->fTimerList);

	timer_pix = TSMILTimingManager_FirstChild(self, self->fTimerList);
	while (timer_pix) {
		TSMILTimingTimer *timer;
		next_timer_pix = TSMILTimingManager_NextItem(self, timer_pix);
		timer = TSMILTimingManager_LocateItem(self, timer_pix);
		type = timer->fType;
		TSMILTimingManager_UnlocateItem(self, timer_pix);
		if (type != SLIM_SMIL_TIMING_TIMER_OFFSET_BEGIN)
			TSMILTimingManager_RemoveItem(self, timer_pix);
		timer_pix = next_timer_pix;
	}
}

void
TSMILTimingManager_Reset(TSMILTimingManager *self)
{
	slim_pix item_pix;

	item_pix = TSMILTimingManager_FirstChild(self, self->fTimingItemList);
	while (item_pix) {
		TSMILTimingItem *item;
		item = TSMILTimingManager_LockItem(self, item_pix);
		TSMILTimimgManager_ResetTimingItem(self, item);
		TSMILTimingManager_UnlockItem(self, item_pix);
		item_pix = TSMILTimingManager_NextItem(self, item_pix);
	}

	SLIM_ASSERT(slim_pix_nil == TSMILTimingManager_FirstChild(self, self->fActivatedItemList));

	TSMILTimingManager_RemoveDynamicTimers(self);
}

void
TSMILTimingManager_FinalizeTimingItem(TSMILTimingManager *self, TSMILTimingItem *in_item)
{
	if (in_item->fBeginValueList) {
		TSMILTimingManager_TidyValueList(self, in_item->fBeginValueList);
		TSMILTimingManager_RemoveItem(self, in_item->fBeginValueList);
		in_item->fBeginValueList = slim_pix_nil;
	}
	if (in_item->fEndValueList) {
		TSMILTimingManager_TidyValueList(self, in_item->fEndValueList);
		TSMILTimingManager_RemoveItem(self, in_item->fEndValueList);
		in_item->fEndValueList = slim_pix_nil;
	}
	TSMILTimingManager_TidyTimingItem(self, in_item);
}

slim_pix
TSMILTimingManager_NewTimingItem(TSMILTimingManager *self)
{
	TSMILTimingItem *item;
	slim_pix pix;

	pix = TSMILTimingManager_NewItem(self, sizeof(TSMILTimingItem));
	if (slim_pix_nil == pix)
		return slim_pix_nil;
	item = TSMILTimingManager_LocateItem(self, pix);
	TSMILTimingManager_TidyTimingItem(self, item);
	TSMILTimingManager_UnlocateItem(self, pix);
	return pix;
}

slim_pix
TSMILTimingManager_FirstActiveEntry(TSMILTimingManager *self)
{
	SLIM_ASSERT(self->fActivatedItemList);
	return TSMILTimingManager_FirstChild(self, self->fActivatedItemList);
}

slim_pix
TSMILTimingManager_NextActiveEntry(TSMILTimingManager *self, slim_pix in_entry_pix)
{
	SLIM_ASSERT(self->fActivatedItemList);
	return TSMILTimingManager_NextItem(self, in_entry_pix);
}

slim_pix
TSMILTimingManager_PeekActiveItemPix(TSMILTimingManager *self, slim_pix in_entry_pix)
{
	slim_pix *entry;
	slim_pix item_pix;

	SLIM_ASSERT(self->fActivatedItemList);
	entry = TSMILTimingManager_LocateItem(self, in_entry_pix);
	item_pix = *entry;
	TSMILTimingManager_UnlocateItem(self, in_entry_pix);
	return item_pix;
}

static void
TSMILTimingManager_ChainOffsetCond(TSMILTimingManager *self, slim_pix in_root_pix, slim_pix in_cond_pix)
{
	slim_pix child_pix;
	TSMILTimingCondition *chaind_cond;
	TSMILTimingCondition *new_cond;
	slim_int new_res, old_res;

	child_pix = TSMILTimingManager_FirstChild(self, in_root_pix);
	if (!child_pix) {
		TSMILTimingManager_ChainChildLast(self, in_root_pix, in_cond_pix);
		return;
	}

	new_cond = TSMILTimingManager_LocateItem(self, in_cond_pix);
	new_res = TSMILTimingCondition_ResolvedTime(new_cond);
	TSMILTimingManager_UnlocateItem(self, in_cond_pix);

	/* ugh! linear search */
	while (child_pix) {
		chaind_cond = TSMILTimingManager_LocateItem(self, child_pix);
		old_res = TSMILTimingCondition_ResolvedTime(chaind_cond);
		TSMILTimingManager_UnlocateItem(self, child_pix);
		if (new_res < old_res) {
			TSMILTimingManager_ChainChildBefore(self, in_root_pix, child_pix, in_cond_pix);
			return;
		}
		child_pix = TSMILTimingManager_NextItem(self, child_pix);
	}

	TSMILTimingManager_ChainChildLast(self, in_root_pix, in_cond_pix);
}

static void
TSMILTimingManager_ChainCondition(TSMILTimingManager *self, slim_pix in_root_pix, slim_pix in_cond_pix)
{
	TSMILTimingCondition *new_cond;
	slim_int type;

	SLIM_ASSERT(in_root_pix);

	new_cond = TSMILTimingManager_LocateItem(self, in_cond_pix);
	type = TSMILTimingCondition_Type(new_cond);
	TSMILTimingManager_UnlocateItem(self, in_cond_pix);

	if (type == SLIM_SMIL_TIMING_CONDITION_OFFSET) {
		TSMILTimingManager_ChainOffsetCond(self, in_root_pix, in_cond_pix);
		return;
	}

	TSMILTimingManager_ChainChildLast(self, in_root_pix, in_cond_pix);
}

static slim_bool
TSMILTimingManager_AppendConditionX(TSMILTimingManager *self, TSMILTimingItem *in_item, TSMILTimingCondition *in_cond, slim_bool in_is_begin)
{
	slim_pix root_pix;
	slim_pix cond_pix;
	TSMILTimingCondition *new_cond;
	slim_pix list_pix;

	if (in_is_begin)
		list_pix = in_item->fBeginValueList;
	else
		list_pix = in_item->fEndValueList;

	if (!list_pix) {
		root_pix = TSMILTimingManager_NewItem(self, 1);
		if (!root_pix)
			return slim_false;
		list_pix = root_pix;
	}

	cond_pix = TSMILTimingManager_NewItem(self, sizeof(TSMILTimingCondition));
	if (!cond_pix)
		return slim_false;

	new_cond = TSMILTimingManager_LockItem(self, cond_pix);
	slim_memcpy(new_cond, in_cond, sizeof(TSMILTimingCondition));
	TSMILTimingCondition_Tidy(new_cond);
	TSMILTimingCondition_SetTimerPix(new_cond, slim_pix_nil);

	if (TSMILTimingCondition_IsOffset(new_cond)) {
		TSMILTimingCondition_Offset *cond_off;
		cond_off = (TSMILTimingCondition_Offset *)new_cond;
		TSMILTimingCondition_SetResolvedTime(new_cond, cond_off->fOffset);
	} else {
		TSMILTimingCondition_SetUnresolved(new_cond);
	}

	TSMILTimingManager_UnlockItem(self, cond_pix);
	TSMILTimingManager_ChainCondition(self, list_pix, cond_pix);

	if (in_is_begin)
		in_item->fBeginValueList = list_pix;
	else
		in_item->fEndValueList = list_pix;

	return slim_true;
}

slim_bool
TSMILTimingManager_AddBeginCondition(TSMILTimingManager *self, TSMILTimingItem *in_item, TSMILTimingCondition *in_cond)
{
	return TSMILTimingManager_AppendConditionX(self, in_item, in_cond, slim_true);
}

slim_bool
TSMILTimingManager_AddEndCondition(TSMILTimingManager *self, TSMILTimingItem *in_item, TSMILTimingCondition *in_cond)
{
	return TSMILTimingManager_AppendConditionX(self, in_item, in_cond, slim_false);
}

static slim_bool
TSMILTimingManager_RegisterBeginConds(TSMILTimingManager *self, slim_pix in_item_pix)
{
	TSMILTimingItem *item;
	slim_pix begin_list_pix;
	slim_pix begin_cond_pix;
	slim_pix timer_pix;
	slim_int res;
	slim_int base_time;

	item = TSMILTimingManager_LocateItem(self, in_item_pix);
	begin_list_pix = item->fBeginValueList;
	base_time = TSMILTimingItem_BaseTime(item);
	TSMILTimingManager_UnlocateItem(self, in_item_pix);

	if (!begin_list_pix) {
		timer_pix = TSMILTimingManager_RegisterAbsTimer(self, SLIM_SMIL_TIMING_TIMER_OFFSET_BEGIN, base_time, in_item_pix, slim_pix_nil);
		if (!timer_pix) {
			return slim_false;
		}
		item = TSMILTimingManager_LocateItem(self, in_item_pix);
		TSMILTimingItem_SetStateWaitingBegin(item);
		TSMILTimingManager_UnlocateItem(self, in_item_pix);
		return slim_true;
	}

	SLIM_ASSERT(begin_list_pix);
	begin_cond_pix = TSMILTimingManager_FirstChild(self, begin_list_pix);
	SLIM_ASSERT(begin_cond_pix);
	while (begin_cond_pix) {
		res = TSMILTimingManager_HandleBeginCond(self, in_item_pix, begin_cond_pix);
		if (!res) {
			return slim_false;
		}
		begin_cond_pix = TSMILTimingManager_NextItem(self, begin_cond_pix);
	}

	return slim_true;
}


static slim_bool
TSMILTimingManager_RegisterEndConds(TSMILTimingManager *self, slim_pix in_item_pix)
{
	TSMILTimingItem *item;
	slim_pix end_list_pix;
	slim_pix end_cond_pix;
	slim_int res;

	item = TSMILTimingManager_LocateItem(self, in_item_pix);
	end_list_pix = item->fEndValueList;
	TSMILTimingManager_UnlocateItem(self, in_item_pix);

	if (end_list_pix) {
		end_cond_pix = TSMILTimingManager_FirstChild(self, end_list_pix);
		SLIM_ASSERT(end_cond_pix);
		while (end_cond_pix) {
			res = TSMILTimingManager_HandleEndCond(self, in_item_pix, end_cond_pix);
			if (!res) {
				return slim_false;
			}
			end_cond_pix = TSMILTimingManager_NextItem(self, end_cond_pix);
		}
	}

	return slim_true;
}

slim_bool
TSMILTimingManager_RegisterTimingItem(TSMILTimingManager *self, slim_pix in_item_pix)
{
	TSMILTimingItem *item;
	slim_bool res;

	SLIM_ASSERT(self->fTimingItemList);

	TSMILTimingManager_ChainChildLast(self, self->fTimingItemList, in_item_pix);

	item = TSMILTimingManager_LocateItem(self, in_item_pix);
	TSMILTimingItem_ResetRestRepeatCounts(item);
	TSMILTimingManager_UnlocateItem(self, in_item_pix);

	res = TSMILTimingManager_RegisterEndConds(self, in_item_pix);
	res = res & TSMILTimingManager_RegisterBeginConds(self, in_item_pix);

	return res;
}

void
TSMILTimingCondition_SetSyncbase(TSMILTimingCondition *self, slim_offlen *in_id, slim_int in_ref_type, slim_int in_offset)
{
	SLIM_ASSERT(in_ref_type == SLIM_SMIL_TIMING_REF_TYPE_BEGIN || in_ref_type == SLIM_SMIL_TIMING_REF_TYPE_END);
	SLIM_ASSERT(in_id->len > 0);

	TSMILTimingCondition_SetType(self, SLIM_SMIL_TIMING_CONDITION_SYNCBASE);
	self->uSyncbase.fTarget.off = in_id->off;
	self->uSyncbase.fTarget.len = in_id->len;
	self->uSyncbase.fRefTypeID = in_ref_type;
	self->uSyncbase.fOffset = in_offset;
}

void
TSMILTimingCondition_SetEvent(TSMILTimingCondition *self, slim_offlen *in_id, slim_int in_ref_type, slim_int in_offset)
{
	TSMILTimingCondition_SetType(self, SLIM_SMIL_TIMING_CONDITION_EVENT);
	self->uEvent.fTarget.off = in_id->off;
	self->uEvent.fTarget.len = in_id->len;
	self->uEvent.fRefTypeID = in_ref_type;
	self->uEvent.fOffset = in_offset;
}

void
TSMILTimingCondition_SetRepeat(TSMILTimingCondition *self, slim_offlen *in_id, slim_int in_iteration, slim_int in_offset)
{
	TSMILTimingCondition_SetType(self, SLIM_SMIL_TIMING_CONDITION_REPEAT);
	self->uRepeat.fTarget.off = in_id->off;
	self->uRepeat.fTarget.len = in_id->len;
	self->uRepeat.fIteration = in_iteration;
	self->uRepeat.fOffset = in_offset;
}

void
TSMILTimingCondition_SetAccesskey(TSMILTimingCondition *self, slim_offlen *in_target, slim_char in_char, slim_int in_offset)
{
	TSMILTimingCondition_SetType(self, SLIM_SMIL_TIMING_CONDITION_ACCESSKEY);
	self->uAccesskey.fTarget.off = in_target->off;
	self->uAccesskey.fTarget.len = in_target->len;
	self->uAccesskey.fChar = in_char;
	self->uAccesskey.fOffset = in_offset;
}



/* ugh! same as slim_www_ss_atoi */
static slim_int
slim_timing_ss_atoi(slim_char *in_s, slim_int in_len, slim_char **out_s, slim_int *out_len)
{
	slim_int retval;
	retval = slim_ss_atoi(in_s, in_len, out_s, out_len);
	if (retval > SLIM_CONFIG_WWW_VALUE_MAX)
		return SLIM_CONFIG_WWW_VALUE_MAX;
	if (retval < SLIM_CONFIG_WWW_VALUE_MIN)
		return SLIM_CONFIG_WWW_VALUE_MIN;
	return retval;
}


static slim_int
slim_ss_parse_int(slim_char *in_s, slim_int in_len, slim_int *out_int)
{
	slim_char *ret_s;
	slim_int ret_len;
	slim_int ret_int;

	ret_int = slim_timing_ss_atoi(in_s, in_len, &ret_s, &ret_len);
	if (ret_len > 0)
		return SLIM_E_INVAL;

	*out_int = ret_int;
	return SLIM_E_OK;
}


static slim_int
slim_ss_parse_decimal_number(slim_char *in_s, slim_int in_len, slim_int *out_int, slim_int *out_frac_nume, slim_int *out_frac_denom, slim_char **out_s, slim_int *out_len)
{
	slim_split_ss ss[2];
	slim_char *s;
	slim_int len;
	slim_int frac_len;

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);

	if (!slim_splboth_char(ss, SLIM_C('.'))) {
		if (ss[1].len < 1)
			return SLIM_E_INVAL;
		*out_int = slim_ss_atoi(ss[1].s, ss[1].len, out_s, out_len);
		*out_frac_nume = 0;
		*out_frac_denom = 1;
		return SLIM_E_OK;
	}

	/* ss[1]: int, ss[0]: frac */
	*out_int = slim_ss_atoi(ss[1].s, ss[1].len, &s, &len);
	if (len > 0)
		return SLIM_E_INVAL;

	slim_ss_atoi(ss[0].s, ss[0].len, &s, &len);
	frac_len = ss[0].len - len;
	/* truncate to 7 decimal places */
	if (frac_len > 7)
		frac_len = 7;
	*out_frac_nume = slim_ss_atoi(ss[0].s, frac_len, slim_nil, slim_nil);

	{
		slim_int mul = 1;

		switch (frac_len) {
		case 1:
			mul = 10; break;
		case 2:
			mul = 100; break;
		case 3:
			mul = 1000; break;
		case 4:
			mul = 10000; break;
		case 5:
			mul = 100000; break;
		case 6:
			mul = 1000000; break;
		case 7:
			mul = 10000000; break;
		default:
			SLIM_ASSERT(slim_false);
		}
		*out_frac_denom = mul;
		SLIM_ASSERT(*out_frac_nume / *out_frac_denom == 0);
	}
	if (out_s)
		*out_s = s;
	if (out_len)
		*out_len = len;
	return SLIM_E_OK;
}


#define CLOCK_VALUE_HOUR_LIMIT ((SLIM_INT_MAX - 3600000) / 3600000)

static slim_int
slim_build_msec(slim_int in_h, slim_int in_m, slim_int in_s, slim_int in_ms)
{
	slim_int hour_fixed;

	hour_fixed = SLIM_MIN(in_h, CLOCK_VALUE_HOUR_LIMIT);
	return hour_fixed * 60 * 60 * 1000 + in_m * 60 * 1000 + in_s * 1000 + in_ms;
}

static slim_int
slim_ss_parse_timecount_value(slim_char *in_s, slim_int in_len, slim_int *out_msec)
{
	slim_int iret;
	slim_char *metric_s;
	slim_int metric_len;
	slim_int int_port;
	slim_int frac_nume, frac_denom;

	iret = slim_ss_parse_decimal_number(in_s, in_len, &int_port, &frac_nume, &frac_denom, &metric_s, &metric_len);
	if (SLIM_E_OK != iret)
		return iret;

	if (metric_len == 0) {
		*out_msec = int_port * 1000;
		if (frac_denom > 1000) {
			/* truncate to 3 decimal places */
			frac_nume = frac_nume / (frac_denom / 1000);
			frac_denom = 1000;
		}
		*out_msec += (frac_nume * 1000) / frac_denom;
		return SLIM_E_OK;
	} else if (metric_len == 1) {
		if (*(in_s + in_len - 1) == SLIM_C('s')) {
			*out_msec = int_port * 1000;
			if (frac_denom > 1000) {
				/* truncate to 3 decimal places */
				frac_nume = frac_nume / (frac_denom / 1000);
				frac_denom = 1000;
			}
			*out_msec += (frac_nume * 1000) / frac_denom;
			return SLIM_E_OK;
		} else if (*(in_s + in_len - 1) == SLIM_C('h')) {
			if (int_port > (SLIM_INT_MAX / 60 / 60 / 1000)) {
				*out_msec = SLIM_INT_MAX;
				return SLIM_TIMING_E_OVERFLOW;
			}
			*out_msec = int_port * 60 * 60 * 1000;
			if (frac_nume > (SLIM_INT_MAX / 60 / 60 / 1000)) {
				*out_msec = SLIM_INT_MAX;
				return SLIM_TIMING_E_OVERFLOW;
			}
			*out_msec += (frac_nume * 60 * 60 * 1000) / frac_denom;
			return SLIM_E_OK;
		}
		return SLIM_E_INVAL;
	} else if (metric_len == 2 && slim_ss_streq_ss((in_s + in_len - 2), 2, SLIM_T("ms"), 2)) {
		*out_msec = int_port;
		/* ignore fractional portion */
		return SLIM_E_OK;
	} else if (metric_len == 3 && slim_ss_streq_ss((in_s + in_len - 3), 3, SLIM_T("min"), 3)) {
		if (int_port > (SLIM_INT_MAX / 60 / 1000)) {
			*out_msec = SLIM_INT_MAX;
			return SLIM_TIMING_E_OVERFLOW;
		}
		*out_msec = int_port * 60 * 1000;
		if (frac_nume > SLIM_INT_MAX / 60 / 1000)
			*out_msec += frac_nume / (frac_denom / 1000 / 60);
		else
			*out_msec += (frac_nume * 60 * 1000) / frac_denom;
		return SLIM_E_OK;
	}

	return SLIM_E_INVAL;
}


static slim_int
slim_ss_parse_fp(slim_char *in_s, slim_int in_len, slim_fixed_point *out_val)
{
	slim_int iret;
	slim_split_ss ss[2];
	slim_int integer;
	slim_int frac_nume, frac_denom;
	slim_char *rest_s;
	slim_int rest_len;

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	slim_ss_zapwhite(&ss[0].s, &ss[0].len);

	iret = slim_ss_parse_decimal_number(in_s, in_len, &integer, &frac_nume, &frac_denom, &rest_s, &rest_len);
	if (SLIM_E_OK != iret)
		return iret;

	if (rest_len > 0)
		return SLIM_E_INVAL;

	*out_val = SLIM_FIXED_POINT(integer, 1) + SLIM_FIXED_POINT(frac_nume, frac_denom);
	return SLIM_E_OK;
}


/*
 * Clock-value         ::= ( Full-clock-value | Partial-clock-value 
 *                          | Timecount-value )
 * Full-clock-value    ::= Hours ":" Minutes ":" Seconds ("." Fraction)?
 * Partial-clock-value ::= Minutes ":" Seconds ("." Fraction)?
 * Timecount-value     ::= Timecount ("." Fraction)? (Metric)?
 * Metric              ::= "h" | "min" | "s" | "ms"
 * Hours               ::= DIGIT+; any positive number
 * Minutes             ::= 2DIGIT; range from 00 to 59
 * Seconds             ::= 2DIGIT; range from 00 to 59
 * Fraction            ::= DIGIT+
 * Timecount           ::= DIGIT+
 * 2DIGIT              ::= DIGIT DIGIT
 * DIGIT               ::= [0-9]
 */
slim_int
slim_ss_parse_clock_value(slim_char *in_s, slim_int in_len, slim_int *out_msec)
{
	slim_int iret;
	slim_int msec;
	slim_int frac_nume, frac_denom;
	slim_int sec;
	slim_int min;
	slim_int hour;
	slim_split_ss ss[2];

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	if (!in_s || in_len <= 0)
		return SLIM_E_INVAL;

	if (!slim_rsplboth_char(ss, SLIM_C(':'))) {
		return slim_ss_parse_timecount_value(ss[1].s, ss[1].len, out_msec);
	}

	/* ss[1]: sec */
	iret = slim_ss_parse_decimal_number(ss[1].s, ss[1].len, &sec, &frac_nume, &frac_denom, slim_nil, slim_nil);
	if (SLIM_E_OK != iret)
		return iret;
	if (sec < 0 || sec > 59)
		return SLIM_E_INVAL;
	if (frac_nume > (SLIM_INT_MAX / 1000))
		msec = frac_nume / (frac_denom / 1000);
	else
		msec = (frac_nume * 1000) / frac_denom;
	if (!slim_rsplboth_char(ss, SLIM_C(':'))) {
		/* may partial-clock-value */
		/* ss[1]: min, ss[0]: null */
		if (ss[1].len != 2)
			return SLIM_E_INVAL;
		iret = slim_ss_parse_int(ss[1].s, ss[1].len, &min);
		if (SLIM_E_OK != iret)
			return iret;
		if (min < 0 || min > 59)
			return SLIM_E_INVAL;
		*out_msec = slim_build_msec(0, min, sec, msec);
		return SLIM_E_OK;
	}

	/* may full-clock-value */
	/* ss[1]: min, ss[0]: hour */
	if (ss[1].len != 2)
		return SLIM_E_INVAL;
	iret = slim_ss_parse_int(ss[1].s, ss[1].len, &min);
	if (SLIM_E_OK != iret)
		return iret;
	if (min < 0 || min > 59)
		return SLIM_E_INVAL;
	iret = slim_ss_parse_int(ss[0].s, ss[0].len, &hour);
	if (SLIM_E_OK != iret)
		return iret;
	*out_msec = slim_build_msec(hour, min, sec, msec);
	return SLIM_E_OK;
}


static slim_int
slim_ss_parse_offset_value(slim_char *in_s, slim_int in_len, slim_int *out_msec)
{
	slim_int iret;
	slim_int sign;
	slim_char *s;
	slim_int len;
	slim_int msec;

	if (in_len < 1)
		return SLIM_E_INVAL;

	s = in_s;
	len = in_len;

	sign = 1;
	if (s[0] == SLIM_C('-')) {
		sign = -1;
		SLIM_SS_INC(s, len);
	} else if (s[0] == SLIM_C('+')) {
		sign = 1;
		SLIM_SS_INC(s, len);
	}
	slim_ss_zapwhite(&s, &len);
	iret = slim_ss_parse_clock_value(s, len, &msec);
	if (SLIM_E_OK != iret)
		return iret;
	msec *= sign;
	*out_msec = msec;
	return SLIM_E_OK;
}


static slim_bool
slim_is_offset_head(slim_int in_char)
{
	if (slim_ishyphen(in_char) || slim_isplus(in_char) || slim_iswhite(in_char))
		return slim_true;
	return slim_false;
}


static slim_bool
TSMILTimingCondition_SetAccessKeyOfflen(TSMILTimingCondition *self, slim_int in_off, slim_int in_len, slim_char *in_contstr)
{
	slim_int iret;
	slim_split_ss ss[2];
	slim_char *str;
	slim_int offset_msec;
	slim_char key_char;
	slim_offlen target_offlen;

	str = in_off + in_contstr;
	SLIM_SPLIT_SS_SET(ss[0], str, in_len);
	SLIM_SS_FORWARD(ss[0].s, ss[0].len, 9);

	offset_msec = 0;
	if (slim_splbefore_delim_ctype_proc(ss, slim_is_offset_head)) {
		iret = slim_ss_parse_offset_value(ss[0].s, ss[0].len, &offset_msec);
		if (SLIM_E_OK != iret)
			return slim_false;
	}

	if (ss[1].len != 3)
		return slim_false;
	if (ss[1].s[0] != SLIM_C('('))
		return slim_false;
	if (*(ss[1].s + ss[1].len - 1) != SLIM_C(')'))
		return slim_false;
	key_char = ss[1].s[1];

	target_offlen.off = in_off;
	target_offlen.len = 12; /* strlen("accessKey(.)") */
	TSMILTimingCondition_SetAccesskey(self, &target_offlen, key_char, offset_msec);

	return slim_true;
}

static slim_bool
TSMILTimingCondition_SetRepeatOfflen(TSMILTimingCondition *self, slim_int in_off, slim_int in_len, slim_char *in_contstr)
{
	slim_int iret;
	slim_split_ss ss[2];
	slim_char *str;
	slim_offlen id;
	slim_int offset_msec;
	slim_int iteration;

	str = in_off + in_contstr;
	SLIM_SPLIT_SS_SET(ss[0], str, in_len);
	slim_ss_zapwhite(&ss[0].s, &ss[0].len);

	/* ss[0]: id, ss[1]: event+offset */
	id.off = 0;
	id.len = 0;
	if (slim_splboth_char(ss, SLIM_C('.'))) {
		if (ss[1].len > 0) {
			id.off = ss[1].s - in_contstr;
			id.len = ss[1].len;
		}
	} else {
		ss[0].s = ss[1].s;
		ss[0].len = ss[1].len;
		ss[1].s = slim_nil;
		ss[1].len = 0;
	}

	offset_msec = 0;
	if (slim_splbefore_delim_ctype_proc(ss, slim_is_offset_head)) {
		iret = slim_ss_parse_offset_value(ss[0].s, ss[0].len, &offset_msec);
		if (SLIM_E_OK != iret)
			return slim_false;
	}

	if (!slim_ss_streq_ss(ss[1].s, 7, SLIM_T("repeat("), 7))
		return slim_false;
	ss[0].s = ss[1].s + 7;
	ss[0].len = ss[1].len - 7;
	iteration = slim_timing_ss_atoi(ss[0].s, ss[0].len, &ss[1].s, &ss[1].len);
	if (ss[1].len != 1 || *ss[1].s != SLIM_C(')'))
		return slim_false;

	TSMILTimingCondition_SetRepeat(self, &id, iteration, offset_msec);

	return slim_true;
}

static slim_int
slim_ss_reference_type(slim_char *in_s, slim_int in_len)
{
	/* syncbase */
	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("begin"), 5))
		return SLIM_SMIL_TIMING_REF_TYPE_BEGIN;
	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("end"), 3))
		return SLIM_SMIL_TIMING_REF_TYPE_END;

	/* repeat */
	if (in_len > 7 && slim_ss_streq_ss(in_s, 7, SLIM_T("repeat("), 7))
		return SLIM_SMIL_TIMING_REF_TYPE_REPEAT;

	/* event */
	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("beginEvent"), 10))
		return SLIM_SMIL_TIMING_REF_TYPE_BEGINEVENT;
	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("endEvent"), 8))
		return SLIM_SMIL_TIMING_REF_TYPE_ENDEVENT;
	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("activate"), 8))
		return SLIM_SMIL_TIMING_REF_TYPE_ACTIVATEEVENT;
	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("focusin"), 7))
		return SLIM_SMIL_TIMING_REF_TYPE_FOCUSINEVENT;
	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("focusout"), 8))
		return SLIM_SMIL_TIMING_REF_TYPE_FOCUSOUTEVENT;
	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("keydown"), 7))
		return SLIM_SMIL_TIMING_REF_TYPE_KEYDOWNEVENT;
	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("keyup"), 5))
		return SLIM_SMIL_TIMING_REF_TYPE_KEYUPEVENT;

	return SLIM_SMIL_TIMING_REF_TYPE_UNKNOWN;
}

static slim_bool
TSMILTimingCondition_SetRefValueOfflen(TSMILTimingCondition *self, slim_int in_off, slim_int in_len, slim_char *in_contstr)
{
	slim_int iret;
	slim_split_ss ss[2];
	slim_char *str;
	slim_offlen id;
	slim_int ref_type;
	slim_int offset_msec;

	str = in_off + in_contstr;
	SLIM_SPLIT_SS_SET(ss[0], str, in_len);

	if (slim_ss_streq_ss(ss[0].s, 9, SLIM_T("accessKey"), 9)) {
		if (TSMILTimingCondition_SetAccessKeyOfflen(self, in_off, in_len, in_contstr))
			return slim_true;
	}

	/* ss[0]: id, ss[1]: event+offset */
	id.off = 0;
	id.len = 0;
	if (slim_splboth_char(ss, SLIM_C('.'))) {
		if (ss[1].len > 0) {
			id.off = ss[1].s - in_contstr;
			id.len = ss[1].len;
		}
	} else {
		ss[0].s = ss[1].s;
		ss[0].len = ss[1].len;
		ss[1].s = slim_nil;
		ss[1].len = 0;
	}

	offset_msec = 0;
	if (slim_splbefore_delim_ctype_proc(ss, slim_is_offset_head)) {
		slim_ss_zapwhite(&ss[0].s, &ss[0].len);
		iret = slim_ss_parse_offset_value(ss[0].s, ss[0].len, &offset_msec);
		if (SLIM_E_OK != iret)
			return slim_false;
	}

	ref_type = slim_ss_reference_type(ss[1].s, ss[1].len);
	if (ref_type == SLIM_SMIL_TIMING_REF_TYPE_UNKNOWN)
		return slim_false;

	/* syncbase */
	if (ref_type == SLIM_SMIL_TIMING_REF_TYPE_BEGIN || ref_type == SLIM_SMIL_TIMING_REF_TYPE_END) {
		if (id.len <= 0)
			return slim_false;
		TSMILTimingCondition_SetSyncbase(self, &id, ref_type, offset_msec);
		return slim_true;
	}

	/* repeat */
	if (ref_type == SLIM_SMIL_TIMING_REF_TYPE_REPEAT)
		return TSMILTimingCondition_SetRepeatOfflen(self, in_off, in_len, in_contstr);

	TSMILTimingCondition_SetEvent(self, &id, ref_type, offset_msec);
	return slim_true;
}


slim_bool
TSMILTimingCondition_SetOfflen(TSMILTimingCondition *self, slim_int in_off, slim_int in_len, slim_char *in_contstr)
{
	slim_int iret;
	slim_split_ss ss[3];
	slim_char *str;

	str = in_off + in_contstr;
	SLIM_SPLIT_SS_SET(ss[0], str, in_len);
	slim_ss_zapwhite(&ss[0].s, &ss[0].len);

	if (ss[0].s[0] == '-' || ss[0].s[0] == '+' || slim_isdigit(ss[0].s[0])) {
		slim_int msec;
		iret = slim_ss_parse_offset_value(ss[0].s, ss[0].len, &msec);
		if (SLIM_E_OK != iret)
			return slim_false;
		TSMILTimingCondition_SetOffset(self, msec);
		return slim_true;
	}

	if (slim_ss_streq_ss(ss[0].s, ss[0].len, SLIM_T("indefinite"), 10)) {
		TSMILTimingCondition_SetIndefinite(self);
		return slim_true;
	}

	if (slim_ss_streq_ss(ss[0].s, 9, SLIM_T("wallclock"), 9)) {
		/* not supported */
	}

	/* syncbase, event, accessKey and repeat */
	return TSMILTimingCondition_SetRefValueOfflen(self, in_off, in_len, in_contstr);
}

slim_bool
TSMILTimingItem_SetDurSS(TSMILTimingItem *self, slim_char *in_s, slim_int in_len)
{
	slim_int iret;
	slim_int msec;

	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("indefinite"), 10)) {
		TSMILTimingItem_SetDurIndefinite(self);
		return slim_true;
	}

	iret = slim_ss_parse_clock_value(in_s, in_len, &msec);
	if (SLIM_E_OK != iret) {
		TSMILTimingItem_SetDurImplicit(self);
		return slim_false;
	}

	if (0 > msec)
		return slim_false;

	TSMILTimingItem_SetDurLength(self, msec);
	return slim_true;
}

/* ugh! same as TSMILTimingItem_SetDurSS */
slim_bool
TSMILTimingItem_SetRepeatDurSS(TSMILTimingItem *self, slim_char *in_s, slim_int in_len)
{
	slim_int msec;

	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("indefinite"), 10)) {
		TSMILTimingItem_SetRepeatDurIndefinite(self);
		return slim_true;
	}

	if (SLIM_E_OK != slim_ss_parse_clock_value(in_s, in_len, &msec)) {
		TSMILTimingItem_SetRepeatDurImplicit(self);
		return slim_false;
	}

	if (msec < 0)
		return slim_false;

	TSMILTimingItem_SetRepeatDurLength(self, msec);
	return slim_true;
}

slim_bool
TSMILTimingItem_SetRepeatCountSS(TSMILTimingItem *self, slim_char *in_s, slim_int in_len)
{
	slim_int iret;
	slim_fixed_point iteration;

	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("indefinite"), 10)) {
		TSMILTimingItem_SetRepeatCountIndefinite(self);
		return slim_true;
	}

	iret = slim_ss_parse_fp(in_s, in_len, &iteration);
	if (SLIM_E_OK != iret) {
		TSMILTimingItem_SetRepeatCountImplicit(self);
		return slim_false;
	}

	/* according to spec, dur value must be greater than 0 */
	if (0 >= iteration) {
		TSMILTimingItem_SetRepeatCountImplicit(self);
		return slim_true;
	}

	TSMILTimingItem_SetRepeatCountIteration(self, iteration);
	return slim_true;
}

static slim_bool
TSMILTimingItem_SetCondListOfflen(TSMILTimingItem *self, TSMILTimingManager *in_mngr, slim_int in_off, slim_int in_len, slim_bool in_is_begin)
{
	slim_char *contstr;
	slim_char *values_str;
	slim_split_ss ss[2];
	TSMILTimingCondition cond;
	slim_bool (*add_cond_proc)(TSMILTimingManager *, TSMILTimingItem *, TSMILTimingCondition *);
	slim_bool split;

	SLIM_ASSERT(in_mngr->fContentString);

	if (in_len <= 0)
		return slim_false;

	if (in_is_begin)
		add_cond_proc = TSMILTimingManager_AddBeginCondition;
	else
		add_cond_proc = TSMILTimingManager_AddEndCondition;

	contstr = TSMILTimingManager_LockContentString(in_mngr, 0);
	values_str = contstr + in_off;
	SLIM_SPLIT_SS_SET(ss[0], values_str, in_len);

	do {
		split = slim_splboth_char(ss, SLIM_C(';'));
		if (ss[1].len > 0) {
			if (!TSMILTimingCondition_SetOfflen(&cond, ss[1].s - contstr, ss[1].len, contstr)) {
				/* invalid value, regard as indefinite */
				TSMILTimingCondition_SetIndefinite(&cond);
			}
			if (!add_cond_proc(in_mngr, self, &cond)) {
				TSMILTimingManager_UnlockContentString(in_mngr);
				return slim_false;
			}
		}
	} while (split);

	TSMILTimingManager_UnlockContentString(in_mngr);
	return slim_true;
}

slim_bool
TSMILTimingItem_SetBeginListOfflen(TSMILTimingItem *self, TSMILTimingManager *in_mngr, slim_int in_off, slim_int in_len)
{
	return TSMILTimingItem_SetCondListOfflen(self, in_mngr, in_off, in_len, slim_true);
}

slim_bool
TSMILTimingItem_SetEndListOfflen(TSMILTimingItem *self, TSMILTimingManager *in_mngr, slim_int in_off, slim_int in_len)
{
	return TSMILTimingItem_SetCondListOfflen(self, in_mngr, in_off, in_len, slim_false);
}

slim_bool
TSMILTimingManager_NotifyEvent(TSMILTimingManager *self, slim_pix in_target_pix, slim_int in_ref_type, slim_int in_time)
{
	return TSMILTimingManager_NotifyChangeState(self, in_target_pix, in_ref_type, 0, in_time);
}

slim_bool
TSMILTimingManager_NotifyEventBySS(TSMILTimingManager *self, slim_char *in_s, slim_int in_len, slim_int in_ref_type, slim_int in_time)
{
	TSMILTimingValueDB *db;
	slim_pix hash_item_pix;
	slim_pix listener_pix;
	TSMILEventListener *listener;
	slim_int timer_type;
	slim_pix timer_pix;

	SLIM_ASSERT(in_ref_type == SLIM_SMIL_TIMING_REF_TYPE_BEGINEVENT ||
				in_ref_type == SLIM_SMIL_TIMING_REF_TYPE_ENDEVENT ||
				in_ref_type == SLIM_SMIL_TIMING_REF_TYPE_ACTIVATEEVENT ||
				in_ref_type == SLIM_SMIL_TIMING_REF_TYPE_FOCUSINEVENT ||
				in_ref_type == SLIM_SMIL_TIMING_REF_TYPE_FOCUSOUTEVENT ||
				in_ref_type == SLIM_SMIL_TIMING_REF_TYPE_KEYDOWNEVENT ||
				in_ref_type == SLIM_SMIL_TIMING_REF_TYPE_KEYUPEVENT);
	SLIM_ASSERT(self->fContentString);

	hash_item_pix = TSMILTimingManager_GetListenerListPixBySS(self, in_s, in_len);
	if (!hash_item_pix)
		return slim_false;

	db = TSMILTimingManager_TimingValueDB(self);
	listener_pix = TSMILTimingValueDB_FirstChild(db, hash_item_pix);
	while (listener_pix) {
		listener = TSMILTimingValueDB_LockItem(db, listener_pix);
		if (listener->fRefTypeID == in_ref_type) {
			if (TSMILTimingManager_IsBeginCondition(self, listener->fRecieverItem, listener->fRecieverCondition)) {

				slim_bool restartable;
				TSMILTimingItem* item;
				item = TSMILTimingManager_LocateItem(self, listener->fRecieverItem);
				restartable = TSMILTimingItem_IsRestartable(item);
				TSMILTimingManager_UnlocateItem(self, listener->fRecieverItem);
				if (!restartable) {
					TSMILTimingValueDB_UnlockItem(db, listener_pix);
					listener_pix = TSMILTimingValueDB_NextItem(db, listener_pix);
					continue;
				}

				timer_type = SLIM_SMIL_TIMING_TIMER_EVENT_BEGIN;
			} else {
				timer_type = SLIM_SMIL_TIMING_TIMER_EVENT_END;
			}
			timer_pix = TSMILTimingManager_RegisterAbsTimer(self, timer_type, listener->fOffset + in_time, listener->fRecieverItem, listener->fRecieverCondition);
			if (!timer_pix) {
				/* ignore */
			}

		}
		TSMILTimingValueDB_UnlockItem(db, listener_pix);
		listener_pix = TSMILTimingValueDB_NextItem(db, listener_pix);
	}

	return slim_true;
}

slim_int
TSMILTimingManager_NotifyAccesskey(TSMILTimingManager *self, slim_char in_char, slim_int in_time)
{
	slim_split_ss target_ss;
	slim_char key_str[12];
	TSMILTimingValueDB *db;
	slim_pix hash_item_pix;
	slim_int hash;
	slim_pix listener_pix;
	TSMILEventListener_Accesskey *listener;
	slim_int timer_type;
	slim_pix timer_pix;

	SLIM_ASSERT(self->fContentString);

	slim_memcpy(key_str, SLIM_T("accessKey("), 10);
	if (('A' <= in_char) && ('Z' >= in_char)) {
		key_str[10] = (slim_char)slim_tolower(in_char);
	} else {
		key_str[10] = in_char;
	}
	key_str[11] = SLIM_C(')');

	target_ss.s = key_str;
	target_ss.len = 12;

	db = TSMILTimingManager_TimingValueDB(self);
	hash_item_pix = TSMILTimingValueDB_Find(db, &target_ss, &hash);
	if (!hash_item_pix)
		return SLIM_E_NOTFOUND;

	listener_pix = TSMILTimingValueDB_FirstChild(db, hash_item_pix);
	while (listener_pix) {
		listener = TSMILTimingValueDB_LockItem(db, listener_pix);
		if (listener->fBase.fRefTypeID == SLIM_SMIL_TIMING_REF_TYPE_ACCESSKEY) {
			/* SLIM_ASSERT(listener->fTargetChar == in_char); */

			if (TSMILTimingManager_IsBeginCondition(self, listener->fBase.fRecieverItem, listener->fBase.fRecieverCondition))
				timer_type = SLIM_SMIL_TIMING_TIMER_EVENT_BEGIN;
			else
				timer_type = SLIM_SMIL_TIMING_TIMER_EVENT_END;
			timer_pix = TSMILTimingManager_RegisterAbsTimer(self, timer_type, listener->fBase.fOffset + in_time, listener->fBase.fRecieverItem, listener->fBase.fRecieverCondition);
			if (!timer_pix) {
				/* ignore */
			}

		}
		TSMILTimingValueDB_UnlockItem(db, listener_pix);
		listener_pix = TSMILTimingValueDB_NextItem(db, listener_pix);
	}

	return SLIM_E_OK;
}


slim_bool
TSMILTimingItem_SetFillSS(TSMILTimingItem *self, slim_char *in_s, slim_int in_len)
{
	slim_char *s;
	slim_int len;

	s = in_s;
	len = in_len;
	slim_ss_zapwhite(&s, &len);

	if (slim_ss_streq_ss(s, len, SLIM_T("freeze"), 6)) {
		TSMILTimingItem_SetFill(self, SLIM_SMIL_TIMING_FILL_FREEZE);
		return slim_true;
	}

	if (slim_ss_streq_ss(s, len, SLIM_T("remove"), 6)) {
		TSMILTimingItem_SetFill(self, SLIM_SMIL_TIMING_FILL_REMOVE);
		return slim_true;
	}

	return slim_false;
}

slim_bool
TSMILTimingItem_SetRestartSS(TSMILTimingItem *self, slim_char *in_s, slim_int in_len)
{
	slim_char *s;
	slim_int len;

	s = in_s;
	len = in_len;
	slim_ss_zapwhite(&s, &len);

	if (slim_ss_streq_ss(s, len, SLIM_T("always"), 6)) {
		TSMILTimingItem_SetRestart(self, SLIM_SMIL_TIMING_RESTART_ALWAYS);
		return slim_true;
	}

	if (slim_ss_streq_ss(s, len, SLIM_T("whenNotActive"), 13)) {
		TSMILTimingItem_SetRestart(self, SLIM_SMIL_TIMING_RESTART_WHENNOTACTIVE);
		return slim_true;
	}

	if (slim_ss_streq_ss(s, len, SLIM_T("never"), 5)) {
		TSMILTimingItem_SetRestart(self, SLIM_SMIL_TIMING_RESTART_NEVER);
		return slim_true;
	}

	return slim_false;
}

slim_pix
TSMILTimingManager_FindItemByID(TSMILTimingManager *self, slim_char *in_s, slim_int in_len)
{
	slim_pix item_pix;
	slim_char *contstr;
	slim_offlen *id;
	TSMILTimingItem *item;
	slim_pix res_pix;

	if (!self->fTimingItemList)
		return slim_pix_nil;

	item_pix = TSMILTimingManager_FirstChild(self, self->fTimingItemList);
	contstr = TSMILTimingManager_LockContentString(self, 0);
	res_pix = slim_pix_nil;
	while (item_pix) {
		item = TSMILTimingManager_LocateItem(self, item_pix);
		id = TSMILTimingItem_ID(item);
		if (slim_ss_streq_ss(id->off + contstr, id->len, in_s, in_len)) {
			TSMILTimingManager_UnlocateItem(self, item_pix);
			res_pix = item_pix;
			break;
		}
		TSMILTimingManager_UnlocateItem(self, item_pix);
		item_pix = TSMILTimingManager_NextItem(self, item_pix);
	}
	TSMILTimingManager_UnlockContentString(self);

	return res_pix;
}

slim_int
TSMILTimingManager_ActivateItemByPix(TSMILTimingManager* self, slim_pix in_pix, slim_int in_time)
{
	slim_pix timer_pix;

	timer_pix = TSMILTimingManager_RegisterAbsTimer(self, SLIM_SMIL_TIMING_TIMER_EVENT_BEGIN, in_time, in_pix, slim_pix_nil);
	if (slim_pix_nil == timer_pix)
		return SLIM_E_NOMEM;

	return SLIM_E_OK;
}

slim_int
TSMILTimingManager_ActivateItemByID(TSMILTimingManager* self, slim_char *in_s, slim_int in_len, slim_int in_time)
{
	slim_pix item_pix;

	item_pix = TSMILTimingManager_FindItemByID(self, in_s, in_len);
	if (slim_pix_nil == item_pix) {
		return SLIM_E_NOTFOUND;
	}
	return TSMILTimingManager_ActivateItemByPix(self, item_pix, in_time);
}

slim_int
TSMILTimingManager_DeactivateItemByPix(TSMILTimingManager* self, slim_pix in_pix, slim_int in_time)
{
	slim_pix timer_pix;

	timer_pix = TSMILTimingManager_RegisterAbsTimer(self, SLIM_SMIL_TIMING_TIMER_EVENT_END, in_time, in_pix, slim_pix_nil);
	if (slim_pix_nil == timer_pix)
		return SLIM_E_NOMEM;

	return SLIM_E_OK;
}

slim_int
TSMILTimingManager_DeactivateItemByID(TSMILTimingManager* self, slim_char *in_s, slim_int in_len, slim_int in_time)
{
	slim_pix item_pix;

	item_pix = TSMILTimingManager_FindItemByID(self, in_s, in_len);
	if (slim_pix_nil == item_pix) {
		return SLIM_E_NOTFOUND;
	}
	return TSMILTimingManager_DeactivateItemByPix(self, item_pix, in_time);
}

slim_bool
TSMILTimingManager_HasNextTimer(TSMILTimingManager *self)
{
	SLIM_ASSERT(self->fTimerList);
	return (slim_pix_nil != self->fNextTimer);
}

#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /* SLIM_CONFIG_USE_SVG */
