/*
	svgbase.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_BASE_H_PRIVATE
#define SLIM_WWW_SVG_BASE_H_PRIVATE


#include <slim/libcore.h>
#include <slim/libeagle.h>
#include <slim/www/ml/svg/svgbase.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

/* error codes */
enum {
	SLIM_SVG_E_OVERFLOW   = SLIM_E_enum_tail -1,
	SLIM_SVG_E_PARTIAL    = SLIM_E_enum_tail -2,
	SLIM_SVG_E_NOTSUPPORT = SLIM_E_enum_tail -3,
	SLIM_SVG_E_YIELD      = SLIM_E_enum_tail -4,
	SLIM_SVG_E_enum_tail  = SLIM_E_enum_tail -5
};

slim_int slim_svg_compute_ret(slim_int in_cur_ret, slim_int in_new_ret);

#define  SLIM_SVG_IS_E_SAFE(e)        \
         (SLIM_E_OK         == (e) || \
          SLIM_E_IOSLEEP    == (e) || \
          SLIM_SVG_E_YIELD  == (e) || \
          SLIM_E_WOULDBLOCK == (e))

#define  SLIM_SVG_IS_E_STAYABLE(e)    \
         (SLIM_E_OK         == (e) || \
          SLIM_E_IOSLEEP    == (e) || \
          SLIM_SVG_E_YIELD  == (e))

#define SLIM_SVG_OFFLEN_SET(offlen, off, len) SLIM_EAGLE_OFFLEN_SET((offlen), (off), (len))

/*
 * opacity : not alpha value! 0 always means transparent
 */
#define SLIM_SVG_OPACITY_TRANSP SLIM_EAGLE_OPACITY_TRANSP
#define SLIM_SVG_OPACITY_OPAQUE SLIM_EAGLE_OPACITY_OPAQUE

/*
 * stay cookie is utility to handle maxstay in progress()
 */
struct TStayCookie_ {
	 slim_int fStart;
	 slim_int fMaxStay;
};
typedef struct TStayCookie_ TStayCookie;

#define   SLIM_SVG_STAY_NEVERBLOCK (-1)

void      TStayCookie_Set(TStayCookie* self, slim_int in_max_stay);
slim_bool TStayCookie_IsStayable(TStayCookie* self);
slim_int  TStayCookie_TimeLeft(TStayCookie* self);

/*
 * utility for instance count limitation.
 */
struct TMemQuota_ {
	slim_byte* fBlock;
	slim_int   fItemSize;
	slim_int   fItemLimit; /* 0 means has no limit */
	slim_int   fItems;
};
typedef struct TMemQuota_ TMemQuota;

struct TMemQuotaHolder_ {
	slim_bool fUsed;
	slim_byte fBody[1]; /* variant length */
};
typedef struct TMemQuotaHolder_ TMemQuotaHolder;

#define SLIM_MEMQUOTA_LIMIT_UNLIMITED (-1)

slim_bool TMemQuota_Initialize(TMemQuota* self, slim_int in_size, slim_int in_limit);
void      TMemQuota_Finalize(TMemQuota* self);
void*     TMemQuota_Allocate(TMemQuota* self);
void      TMemQuota_Free(TMemQuota* self, void* in_item);
#define   TMemQuota_HasLimit(self) (SLIM_MEMQUOTA_LIMIT_UNLIMITED != (self)->fItemLimit)
#define   TMemQuota_HasRoom(self) ((!TMemQuota_HasLimit(self)) || ((self)->fItems < (self)->fItemLimit))
#define   TMemQuota_Items(self) ((self)->fItems)

/*
 * Bounding Box caclculation for DOM
 */
struct TSVGBBoxRect_ {
	TRect fBase;
	slim_bool fIsNull;
};
typedef struct TSVGBBoxRect_ TSVGBBoxRect;

void TSVGBBoxRect_SetNull(TSVGBBoxRect *self);
#define TSVGBBoxRect_IsNull(self) ((self)->fIsNull)
#define TSVGBBoxRect_Copy(self, in_bbox) slim_memcpy((self), (in_bbox), sizeof(TSVGBBoxRect))
void TSVGBBoxRect_SetXYWH(TSVGBBoxRect *self, slim_int in_x, slim_int in_y, slim_int in_w, slim_int in_h);
void TSVGBBoxRect_SetXYWHFxp(TSVGBBoxRect *self, slim_fxp in_x, slim_fxp in_y, slim_fxp in_w, slim_fxp in_h);
void TSVGBBoxRect_SetRect(TSVGBBoxRect *self, TRect *in_r);
void TSVGBBoxRect_UnionRect(TSVGBBoxRect *self, TRect *in_r);
slim_bool TSVGBBoxRect_EqualInts(TSVGBBoxRect *self, slim_int in_x, slim_int in_y, slim_int in_w, slim_int in_h);

#define TRect_SVG_IntersectRect(self, in_r, out_r) TRect_EAGLE_IntersectRect((self), (in_r), (out_r))
#define TRect_SVG_SetXYWHFxp(self, in_x, in_y, in_w, in_h) TRect_EAGLE_SetXYWHFxp((self), (in_x), (in_y), (in_w), (in_h))
#define TRect_SVG_UnionRect(self, in_r, out_r) TRect_EAGLE_UnionRect((self), (in_r), (out_r))

#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVG_BASE_H_PRIVATE*/

