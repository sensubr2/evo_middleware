/*
	slim_svg_base.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/private/www/ml/svg/svgbase.h>

#ifdef SLIM_CONFIG_USE_SVG

/*
 * SLIM_E_OK < SLIM_E_IOSLEEP < SLIM_E_WOULDBLOCK < SLIM_E_*
 */ 
slim_int
slim_svg_compute_ret(slim_int in_cur_ret, slim_int in_new_ret)
{
	slim_int ret;

	switch (in_cur_ret) {
	case SLIM_E_OK:
		ret = in_new_ret;
		break;
	case SLIM_E_IOSLEEP:
		switch (in_new_ret) {
		case SLIM_E_OK:
			ret = in_cur_ret;
			break;
		default:
			ret = in_new_ret;
			break;
		}
		break;
	case SLIM_E_WOULDBLOCK:
		switch (in_new_ret) {
		case SLIM_E_OK:
		case SLIM_E_IOSLEEP:
			ret = in_cur_ret;
			break;
		default:
			ret = in_new_ret;
			break;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		ret = in_cur_ret;
		break;
	}

	return ret;
}


void
TStayCookie_Set(TStayCookie* self, slim_int in_max_stay)
{
	self->fStart   = slimGetTickCount();
	self->fMaxStay = in_max_stay;
}

slim_bool
TStayCookie_IsStayable(TStayCookie* self)
{
	return ((self->fMaxStay == SLIM_SVG_STAY_NEVERBLOCK) || (slimGetTickCount() - self->fStart < self->fMaxStay));
}

slim_int
TStayCookie_TimeLeft(TStayCookie* self)
{
	if (0 <= self->fMaxStay) {
		slim_int passed, left;
		passed = slimGetTickCount() - self->fStart;
		left =  self->fMaxStay - passed;
		return left < 0 ? 0 : left ;
	} else {
		return SLIM_INT_MAX;
	}
}

#define  SLIM_MEMQUOTA_ITEMOFFSET SLIM_OFFSETOF(TMemQuotaHolder, fBody)
#define  MemQuota_Ptr(holder) ((slim_byte*)holder)
#define  MemQuota_HolderItem(holder) ((void*)(MemQuota_Ptr(holder) + SLIM_MEMQUOTA_ITEMOFFSET))
#define  MemQuota_ItemHolder(item) ((TMemQuotaHolder*)(MemQuota_Ptr(item) - SLIM_MEMQUOTA_ITEMOFFSET))
#define TMemQuota_HolderSize(self) ((self)->fItemSize + SLIM_MEMQUOTA_ITEMOFFSET)
#define TMemQuota_BlockSize(self) (TMemQuota_HolderSize(self)*((self)->fItemLimit))

#ifdef SLIM_CONFIG_DEBUG
static void
TMemQuota_DebugClear(TMemQuota* self)
{
	slim_int i, sz;

	sz  = TMemQuota_HolderSize(self);
	for (i=0; i<self->fItemLimit; ++i) {
		TMemQuotaHolder* holder;
		void* item;
		holder = (TMemQuotaHolder*)(self->fBlock + i*sz);
		item   = MemQuota_HolderItem(holder);
		slim_memset(item, SLIM_C('x'), self->fItemSize);
	}
}
#else
#define TMemQuota_DebugClear(self) ((void*)0)
#endif

slim_bool
TMemQuota_Initialize(TMemQuota* self, slim_int in_size, slim_int in_limit)
{
	SLIM_ASSERT(0 <= in_size);
	SLIM_ASSERT(0 <= in_limit || in_limit == SLIM_MEMQUOTA_LIMIT_UNLIMITED);

	self->fBlock     = slim_nil;
	self->fItemSize  = in_size;
	self->fItemLimit = in_limit;
	self->fItems = 0;

	if (0 <= self->fItemLimit) {
		self->fBlock = slim_memory_zeroalloc(TMemQuota_BlockSize(self));
		if (!self->fBlock) {
			SLIM_SVG_TRACE();
			return slim_false;
		}

		TMemQuota_DebugClear(self);
	}


	return slim_true;
}

void
TMemQuota_Finalize(TMemQuota* self)
{
	SLIM_ASSERT(0 == self->fItems);
	SLIM_ASSERT(TMemQuota_HasLimit(self) || self->fBlock);

	if (self->fBlock) {
		slim_memory_free(self->fBlock);
		self->fBlock = slim_nil; /* for safe */
	}
}

static TMemQuotaHolder*
TMemQuota_AllocHolder(TMemQuota* self)
{
	slim_int i, sz;
	TMemQuotaHolder* ret;

	SLIM_ASSERT(TMemQuota_HasLimit(self));

	ret = slim_nil;
	sz  = TMemQuota_HolderSize(self);
	for (i=0; i<self->fItemLimit; ++i) {
		TMemQuotaHolder* h;
		h = (TMemQuotaHolder*)(self->fBlock + i*sz);
		if (!h->fUsed) {
			h->fUsed = slim_true;
			ret = h;
			break;
		}
	}

	SLIM_ASSERT(ret && ret->fUsed);
	return ret;
}

static void
TMemQuota_FreeHolder(TMemQuota* self, TMemQuotaHolder* in_holder)
{
	SLIM_ASSERT(TMemQuota_HasLimit(self));
	SLIM_ASSERT(in_holder->fUsed);
	in_holder->fUsed = slim_false;
}


void*
TMemQuota_Allocate(TMemQuota* self)
{
	void* ret;
	TMemQuotaHolder* holder;

	SLIM_ASSERT(TMemQuota_HasRoom(self));
	if (TMemQuota_HasLimit(self)) {
		holder = TMemQuota_AllocHolder(self);
		if (holder) {
			ret = MemQuota_HolderItem(holder);
		} else {
			ret = slim_nil;
		}
	} else {
		ret = slim_memory_alloc(self->fItemSize);
	}

	if (ret) {
		slim_memset(ret, 0, sizeof(self->fItemSize));
		self->fItems++;
	} else {
		SLIM_SVG_TRACE();
	}

	return ret;
}

void
TMemQuota_Free(TMemQuota* self, void* in_item)
{
	TMemQuotaHolder* holder;

	SLIM_ASSERT(0 < self->fItems);

	slim_memset(in_item, 0, self->fItemSize);

	if (TMemQuota_HasLimit(self)) {
		holder = MemQuota_ItemHolder(in_item);
		TMemQuota_FreeHolder(self, holder);
	} else {
		slim_memory_free(in_item);
	}

	self->fItems--;
}

void
TSVGBBoxRect_SetNull(TSVGBBoxRect *self)
{
	slim_bool ok;

	self->fIsNull = slim_true;
	ok = TRect_SetXYWH(&(self->fBase), 0, 0, 0, 0); /* for safety */
	SLIM_ASSERT(ok);
}

void
TSVGBBoxRect_SetXYWH(TSVGBBoxRect* self, slim_int in_x, slim_int in_y, slim_int in_w, slim_int in_h)
{
	slim_bool ok;

	SLIM_ASSERT(in_w >= 0);
	SLIM_ASSERT(in_h >= 0);

	self->fIsNull = slim_false;
	ok = TRect_SetXYWH(&(self->fBase), in_x, in_y, in_w, in_h);
	SLIM_ASSERT(ok);
}

void
TSVGBBoxRect_SetXYWHFxp(TSVGBBoxRect *self, slim_fxp in_x, slim_fxp in_y, slim_fxp in_w, slim_fxp in_h)
{
	TFXPRect fr;
	TRect r;

	SLIM_ASSERT(SLIM_FXP_GEZ(in_w));
	SLIM_ASSERT(SLIM_FXP_GEZ(in_h));

	self->fIsNull = slim_false;
	TFXPRect_SetXYWH(&fr, in_x, in_y, in_w, in_h);
	TFXPRect_Rect(&fr, &r);
	TSVGBBoxRect_SetRect(self, &r);
}

void
TSVGBBoxRect_SetRect(TSVGBBoxRect* self, TRect *in_r)
{
	SLIM_ASSERT(in_r->fWidth >= 0);
	SLIM_ASSERT(in_r->fHeight >= 0);

	self->fIsNull = slim_false;
	TRect_SetRect(&(self->fBase), in_r);
}

void
TSVGBBoxRect_UnionRect(TSVGBBoxRect *self, TRect *in_r)
{
	slim_int r0r, r0b, r1r, r1b;

	SLIM_ASSERT(self->fBase.fWidth >= 0);
	SLIM_ASSERT(self->fBase.fHeight >= 0);
	SLIM_ASSERT(in_r->fWidth >= 0);
	SLIM_ASSERT(in_r->fHeight >= 0);

	if (TSVGBBoxRect_IsNull(self)) {
		TSVGBBoxRect_SetRect(self, in_r);
	} else {
		r0r = self->fBase.fX + self->fBase.fWidth;
		r0b = self->fBase.fY + self->fBase.fHeight;
		r1r = in_r->fX + in_r->fWidth;
		r1b = in_r->fY + in_r->fHeight;
		self->fBase.fX = SLIM_MIN(self->fBase.fX, in_r->fX);
		self->fBase.fWidth = SLIM_MAX(r0r, r1r) - self->fBase.fX;
		self->fBase.fY = SLIM_MIN(self->fBase.fY, in_r->fY);
		self->fBase.fHeight = SLIM_MAX(r0b, r1b) - self->fBase.fY;
	}

	SLIM_ASSERT(self->fBase.fWidth >= 0);
	SLIM_ASSERT(self->fBase.fHeight >= 0);
}

slim_bool
TSVGBBoxRect_EqualInts(TSVGBBoxRect *self, slim_int in_x, slim_int in_y, slim_int in_w, slim_int in_h)
{
	if(TSVGBBoxRect_IsNull(self)) {
		return slim_false;
	} else {
		return (self->fBase.fX == in_x) && (self->fBase.fY == in_y) && (self->fBase.fWidth == in_w) && (self->fBase.fHeight == in_h);
	}
}

#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /* SLIM_CONFIG_USE_SVG */
