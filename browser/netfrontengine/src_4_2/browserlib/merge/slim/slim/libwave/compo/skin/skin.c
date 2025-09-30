/*
	skin.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/wave/wvskinid.h>
#include <slim/wave/skin.h>

#define WAVE_SKIN_MAX_OFFSCREEN_SIZE	0 * 0

#ifdef WAVE_RESOURCE_STATIC
#define XSTYLE(id) id##_STYLE
#define XSKIN(id) id##_SKIN
#else
#define XSTYLE(id) (id)
#define XSKIN(id) (id)
#endif

#define ApplyScrollbarStyle(wave, s, id) \
	SkinScrollBar_ApplyStyle(wave, (TStyleResource)XSTYLE(id))
#define ApplySystemStyle(wave, id) \
	{ \
	    slim_int sz; \
		TGUIStyle *cs, *ss; \
		cs = (TGUIStyle *)TWave_GUIStyle_SystemStyle(wave); \
		ss = (TGUIStyle *)GetStyle(XSTYLE(id), &sz); \
		if (sz == sizeof(TGUIStyle) - sizeof(TScrollBarStyle)) { \
		    slim_int oid, od; \
			oid = cs->fKeyRepeatInitialDelay; \
			od = cs->fKeyRepeatDelay; \
			slim_memcpy((slim_opaque)cs, (slim_opaque)ss, sizeof(TGUIStyle) - sizeof(TScrollBarStyle)); \
			cs->fKeyRepeatInitialDelay = oid; \
			cs->fKeyRepeatDelay = od; \
		} else \
			SLIM_DP(("ApplySystemStyle() failed.")); \
		if (ss != slim_nil) \
			DeleteStyle((slim_opaque)ss); \
	}

/* internal data structure */
struct TSkinCacheItem_ {
	slim_int fID;

	slim_opaque fStyle;
	slim_int fStyleSize;

	TSkinPart *fSkin;
	slim_int fSkinSize;
};
typedef struct TSkinCacheItem_ TSkinCacheItem;
#define TSkinCacheVisit					TArrayVisit
#define	TSkinCache_Length(a)			TOpaqueArray_Length((a))
#define	TSkinCache_First(a)				(0)
#define	TSkinCache_Last(a)				(TOpaqueArray_Length(a) - 1)
#define	TSkinCache_BeginVisit(a,b,c)	TOpaqueArray_BeginVisit((a),(b),(c))
#define	TSkinCache_EndVisit(a,b)		TOpaqueArray_EndVisit((a),(b))
#define	TSkinCache_Nth(a,b)				(b)
#define	TSkinCache_VisitAt(a,b,c)		TOpaqueArray_VisitAt((a),(b),(c))
#define	TSkinCache_GetItem(a,b)		TOpaqueArray_GetItem((a),(b))
#define	TSkinCache_SetItem(a,b,c)		TOpaqueArray_SetItem((a),(b),(c))
#define	TSkinCache_Append(a,b)			TOpaqueArray_Append((a),(b))
#define	TSkinCache_RemoveLast(a)		TOpaqueArray_RemoveLast((a))

static slim_int TSkinCache_Initialize(TSkinCache *in_cache);
static slim_int TSkinCache_Finalize(TSkinCache *in_cache);
static slim_int TSkinCache_Load(TSkinCache *in_cache);
static slim_bool TSkinCache_Find(TSkinCache *in_cache, slim_int in_id, TSkinCacheItem *out_item);

void
skin_initialize(TWave *in_wave)
{
	/* skin */
	TSkinCache_Initialize(&in_wave->fSkinCache);
	TSkinCache_Load(&in_wave->fSkinCache);

	SkinMenuCompo_RegisterClass(in_wave);
	SkinTabCompo_RegisterClass(in_wave);
	SkinChoiceCompo_RegisterClass(in_wave);
	SkinLabelCompo_RegisterClass(in_wave);
	SkinListCompo_RegisterClass(in_wave);
	SkinTextBoxCompo_RegisterClass(in_wave);
	SkinProgressCompo_RegisterClass(in_wave);
	SkinDialogCompo_RegisterClass(in_wave);
	SkinTableCompo_RegisterClass(in_wave);
	SkinButtonCompo_RegisterClass(in_wave);

	if (!SkinScrollBar_RegisterClass(in_wave, WAVE_SKIN_SCROLLBAR, WAVE_SKIN_SCROLLBAR)) {
		ApplyScrollbarStyle(in_wave, TScrollBarStyle, WAVE_SKIN_SCROLLBAR);
	}
	ApplySystemStyle(in_wave, WAVE_SKIN_SYSTEM);

}

slim_bool
skin_update(TWave *in_wave)
{
	TSkinCache_Finalize(&in_wave->fSkinCache);
	TSkinCache_Initialize(&in_wave->fSkinCache);
	TSkinCache_Load(&in_wave->fSkinCache);

	if (!SkinScrollBar_UpdateClassSkin(in_wave,  WAVE_SKIN_SCROLLBAR, WAVE_SKIN_SCROLLBAR)){
		return slim_false;
	}

	SkinButtonCompo_UpdateClassSkin(in_wave);
	SkinChoiceCompo_UpdateClassSkin(in_wave);
	SkinDialogCompo_UpdateClassSkin(in_wave);
	SkinLabelCompo_UpdateClassSkin(in_wave);
	SkinListCompo_UpdateClassSkin(in_wave);
	SkinMenuCompo_UpdateClassSkin(in_wave);
	SkinProgressCompo_UpdateClassSkin(in_wave);
	SkinTabCompo_UpdateClassSkin(in_wave);
	SkinTableCompo_UpdateClassSkin(in_wave);
	SkinTextBoxCompo_UpdateClassSkin(in_wave);

	ApplySystemStyle(in_wave, WAVE_SKIN_SYSTEM);
	return slim_true;
}

void
skin_finalize(TWave *in_wave)
{
	SkinMenuCompo_UnregisterClass(in_wave);
	SkinTabCompo_UnregisterClass(in_wave);
	SkinChoiceCompo_UnregisterClass(in_wave);
	SkinLabelCompo_UnregisterClass(in_wave);
	SkinListCompo_UnregisterClass(in_wave);
	SkinTextBoxCompo_UnregisterClass(in_wave);
	SkinProgressCompo_UnregisterClass(in_wave);
	SkinDialogCompo_UnregisterClass(in_wave);
	SkinTableCompo_UnregisterClass(in_wave);
	SkinButtonCompo_UnregisterClass(in_wave);
	SkinScrollBar_UnregisterClass(in_wave);

	TSkinCache_Finalize(&in_wave->fSkinCache);
}

TSkinPart *
skin_load_parts(TSkinResource in_skin, slim_int *out_size)
{
	TSkinPart *skin;
	slim_int size, i;

	skin = (TSkinPart *)GetSkin(in_skin, &size);
	if (skin) {
		*out_size = size;
		for (i = 0; i < size / sizeof(TSkinPart); i++)
			skin[i].fPixelMap = GetPixelMapHandle(skin[i].fPixelMapID);
		return skin;
	}
	return slim_nil;
}

void
skin_dispose_parts(slim_int in_size, TSkinPart *in_skin)
{
	slim_int i;

	if (in_skin) {
		for (i = 0; i < in_size / sizeof(TSkinPart); i++) {
			if (in_skin[i].fPixelMap)
				DeletePixelMapHandle(in_skin[i].fPixelMap);
		}
		DeleteSkin((slim_opaque)in_skin);
	}
}

slim_bool
skin_find(TWave *in_wave, slim_int in_id, TSkinPart **out_skin, slim_int *out_skin_size, slim_opaque *out_style, slim_int *out_style_size)
{
	TSkinCacheItem item;
	slim_bool ret;

	*out_skin = slim_nil;
	*out_style = slim_nil;
	*out_skin_size = 0;
	*out_style_size = 0;
	if (in_id < 0)
		return slim_false;
	ret = TSkinCache_Find(&in_wave->fSkinCache, in_id, &item);
	if (ret) {
		*out_skin = item.fSkin;
		*out_skin_size = item.fSkinSize;
		*out_style = item.fStyle;
		*out_style_size = item.fStyleSize;
	}
	return ret;
}

slim_opaque
skin_load_style(TWave *in_wave, slim_int in_id, slim_int in_size, slim_opaque in_default)
{
	TSkinCacheItem item;
	slim_bool ret;

	ret = TSkinCache_Find(&in_wave->fSkinCache, in_id, &item);
	if (ret) {
		if (item.fStyleSize == in_size)
			return (slim_opaque)item.fStyle;
	}
	return in_default;
}

slim_bool
skin_tile_pixelmap(TGraphics *in_g, TRect *in_dst, TWWWPixelMap *in_src, slim_int in_x0, slim_int in_x1, slim_int in_y0, slim_int in_y1)
{
	TRect dr, sr;
	slim_int ycnt, yrest, y;
	slim_int xcnt, xrest, x;
	slim_int i, tile_width;

	SLIM_ENTER(skin_tile_pixelmap);

	TRect_SetXYWH(&dr, in_dst->fX, in_dst->fY, 0, 0);

	if (in_x0 != in_x1) {
		tile_width = in_dst->fWidth - (in_x0 + (in_src->fWidth - in_x1));
		xrest = tile_width % (in_x1 - in_x0);
		xcnt = tile_width / (in_x1 - in_x0);
	}

	if (in_y0 != in_y1) {
		tile_width = in_dst->fHeight - (in_y0 + (in_src->fHeight - in_y1));
		yrest = tile_width % (in_y1 - in_y0);
		ycnt = tile_width / (in_y1 - in_y0);
	}

	/* draw lu/cu/ru blocks */
	if (in_y0 != 0) {
		/* lu */
		if (in_x0 != 0) {
			TRect_SetXYWH(&sr, 0, 0, in_x0, in_y0);
			TRect_SetRect(&dr, &sr);
			TRect_Offset(&dr, in_dst->fX, in_dst->fY);
			TGraphics_BitBlt(in_g, &dr, in_src, &sr);
			dr.fX += dr.fWidth;
		}
		/* cu */
		if (in_x0 != in_x1) {
			TRect_SetXYWH(&sr, in_x0, 0, in_x1 - in_x0, in_y0);
			TRect_SetRect(&dr, &sr);
			TRect_Offset(&dr, in_dst->fX, in_dst->fY);
			for (i = 0; i < xcnt; i++) {
				TGraphics_BitBlt(in_g, &dr, in_src, &sr);
				TRect_Offset(&dr, in_x1 - in_x0, 0);
			}
			if (xrest > 0) {
				sr.fWidth = xrest;
				dr.fWidth = xrest;

				TGraphics_BitBlt(in_g, &dr, in_src, &sr);
				dr.fX += xrest;
			}
		}

		/* ru */
		if (in_x1 != in_src->fWidth) {
			TRect_SetXYWH(&sr, in_x1, 0, in_src->fWidth - in_x1, in_y0);
			TRect_SetXYWH(&dr, dr.fX, dr.fY, in_dst->fX + in_dst->fWidth - dr.fX, in_y0);
			TGraphics_BitBlt(in_g, &dr, in_src, &sr);
		}
	}
	/* draw lc/cc/rc blocks */
	if (in_y0 != in_y1) {
		for (y = 0; y < ycnt; y++) {
			/* lc */
			if (in_x0 != 0) {
				TRect_SetXYWH(&sr, 0, in_y0, in_x0, in_y1 - in_y0);
				TRect_SetRect(&dr, &sr);
				TRect_Offset(&dr, in_dst->fX, in_dst->fY);
				TRect_Offset(&dr, 0, y * (in_y1 - in_y0));
				TGraphics_BitBlt(in_g, &dr, in_src, &sr);
				dr.fX += dr.fWidth;
			}
			/* cc */
			if (in_x0 != in_x1) {
				TRect_SetXYWH(&sr, in_x0, in_y0, in_x1 - in_x0, in_y1 - in_y0);
				TRect_SetRect(&dr, &sr);
				TRect_Offset(&dr, in_dst->fX, in_dst->fY);
				TRect_Offset(&dr, 0, y * (in_y1 - in_y0));
				for (x = 0; x < xcnt; x++) {
					TGraphics_BitBlt(in_g, &dr, in_src, &sr);
					TRect_Offset(&dr, in_x1 - in_x0, 0);
				}
				if (xrest > 0) {
					sr.fWidth = xrest;
					dr.fWidth = xrest;

					TGraphics_BitBlt(in_g, &dr, in_src, &sr);
					dr.fX += xrest;
				}
			}

			/* rc */
			if (in_x1 != in_src->fWidth) {
				TRect_SetXYWH(&sr, in_x1, in_y0, in_src->fWidth - in_x1, in_y1 - in_y0);
				TRect_SetXYWH(&dr, dr.fX, dr.fY, in_dst->fX + in_dst->fWidth - dr.fX, in_y1 - in_y0);
				TGraphics_BitBlt(in_g, &dr, in_src, &sr);
			}
		}
		if (yrest > 0) {
			/* lc */
			if (in_x0 != 0) {
				TRect_SetXYWH(&sr, 0, in_y0, in_x0, yrest);
				TRect_SetRect(&dr, &sr);
				TRect_Offset(&dr, in_dst->fX, in_dst->fY);
				TRect_Offset(&dr, 0, y * (in_y1 - in_y0));
				TGraphics_BitBlt(in_g, &dr, in_src, &sr);
				dr.fX += dr.fWidth;
			}
			/* cc */
			if (in_x0 != in_x1) {
				TRect_SetXYWH(&sr, in_x0, in_y0, in_x1 - in_x0, yrest);
				TRect_SetRect(&dr, &sr);
				TRect_Offset(&dr, in_dst->fX, in_dst->fY);
				TRect_Offset(&dr, 0, y * (in_y1 - in_y0));
				for (x = 0; x < xcnt; x++) {
					TGraphics_BitBlt(in_g, &dr, in_src, &sr);
					TRect_Offset(&dr, in_x1 - in_x0, 0);
				}
				if (xrest > 0) {
					sr.fWidth = xrest;
					dr.fWidth = xrest;

					TGraphics_BitBlt(in_g, &dr, in_src, &sr);
					dr.fX += xrest;
				}
			}

			/* rc */
			if (in_x1 != in_src->fWidth) {
				TRect_SetXYWH(&sr, in_x1, in_y0, in_src->fWidth - in_x1, yrest);
				TRect_SetXYWH(&dr, dr.fX, dr.fY, in_dst->fX + in_dst->fWidth - dr.fX, yrest);
				TGraphics_BitBlt(in_g, &dr, in_src, &sr);
			}
		}
	}
	/* draw ld/cd/rd blocks */
	if (in_y1 != in_src->fHeight) {
		y = in_dst->fHeight - (in_src->fHeight - in_y1);
		/* ld */
		if (in_x0 != 0) {
			TRect_SetXYWH(&sr, 0, in_y1, in_x0, in_src->fHeight - in_y1);
			TRect_SetRect(&dr, &sr);
			dr.fY = y;
			TRect_Offset(&dr, in_dst->fX, in_dst->fY);
			TGraphics_BitBlt(in_g, &dr, in_src, &sr);
			dr.fX += dr.fWidth;
		}
		/* cd */
		if (in_x0 != in_x1) {
			TRect_SetXYWH(&sr, in_x0, in_y1, in_x1 - in_x0, in_src->fHeight - in_y1);
			TRect_SetRect(&dr, &sr);
			dr.fY = y;
			TRect_Offset(&dr, in_dst->fX, in_dst->fY);
			for (i = 0; i < xcnt; i++) {
				TGraphics_BitBlt(in_g, &dr, in_src, &sr);
				TRect_Offset(&dr, in_x1 - in_x0, 0);
			}
			if (xrest > 0) {
				sr.fWidth = xrest;
				dr.fWidth = xrest;

				TGraphics_BitBlt(in_g, &dr, in_src, &sr);
				dr.fX += xrest;
			}
		}

		/* rd */
		if (in_x1 != in_src->fWidth) {
			TRect_SetXYWH(&sr, in_x1, in_y1, in_src->fWidth - in_x1, in_src->fHeight - in_y1);
			TRect_SetXYWH(&dr, dr.fX, dr.fY, in_dst->fX + in_dst->fWidth - dr.fX, in_src->fHeight - in_y1);
			TGraphics_BitBlt(in_g, &dr, in_src, &sr);
		}
	}
	return slim_true;
}

static void
skin_draw_tiling_horizontal(TGraphics *in_g, TRect *in_dst, slim_int in_width)
{
	TRect dr;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_int cnt, rest, i, w;
#else
	slim_int cnt, i, w;
#endif

	w = in_width;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	rest = in_dst->fWidth % w;
#endif
	cnt = in_dst->fWidth / w;

	TRect_SetRect(&dr, in_dst);
	dr.fWidth = in_width;

	i = 1;
	cnt -= i;
	while (i <= cnt) {
		dr.fWidth += w;
		TGraphics_CopyArea(in_g, &dr, w, 0);
		cnt -= i;
		i <<= 1;
		w <<= 1;
	}
	TRect_Offset(&dr, w, 0);
	if (i) {
		w = in_width * cnt;
		TRect_Offset(&dr, -w, 0);
		dr.fWidth = w * 2;
		TGraphics_CopyArea(in_g, &dr, w, 0);
		TRect_Offset(&dr, w << 1, 0);
	}
}

static void
skin_draw_tiling_vertical(TGraphics *in_g, TRect *in_dst, slim_int in_height)
{
	TRect dr;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_int cnt, rest, i, h;
#else
	slim_int cnt, i, h;
#endif

	h = in_height;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	rest = in_dst->fHeight % h;
#endif
	cnt = in_dst->fHeight / h;

	TRect_SetRect(&dr, in_dst);
	dr.fHeight = h;
	SLIM_ASSERT(cnt != 0);

	i = 1;
	cnt -= i;
	while (i <= cnt) {
		dr.fHeight += h;
		TGraphics_CopyArea(in_g, &dr, 0, h);
		cnt -= i;
		i <<= 1;
		h <<= 1;
	}
	TRect_Offset(&dr, 0, h);
	if (i) {
		h = in_height * cnt;
		TRect_Offset(&dr, 0, -h);
		dr.fHeight = h * 2;
		TGraphics_CopyArea(in_g, &dr, 0, h);
		TRect_Offset(&dr, 0, h << 1);
	}
}

slim_bool
skin_tile_pixelmap_copy(TGraphics *in_g, TRect *in_dst, TWWWPixelMap *in_src, slim_int in_x0, slim_int in_x1, slim_int in_y0, slim_int in_y1)
{
	TRect dr, sr;
	SLIM_ENTER(skin_tile_pixelmap_copy);

	/* Ugh!  This function may not work if the graphics has complex update region. */

	/* check arguments */
	if ((in_x0 < 0 && in_src->fWidth <= in_x0)
		 || (in_x1 < 0 && in_src->fWidth < in_x1)) {
		TRect sr;

		TRect_SetRect(&sr, in_dst);
		TRect_Offset0(&sr);
		TGraphics_BitBlt(in_g, in_dst, in_src, &sr);
	    return slim_false;
	}
	if ((in_y0 < 0 && in_src->fHeight <= in_y0)
		 || (in_y1 < 0 && in_src->fHeight < in_y1)) {
		TRect sr;

		TRect_SetRect(&sr, in_dst);
		TRect_Offset0(&sr);
		TGraphics_BitBlt(in_g, in_dst, in_src, &sr);
		return slim_false;
	}
	if (in_src->fWidth > in_dst->fWidth
		|| in_src->fHeight > in_dst->fHeight) {
		TRect sr;

		TRect_SetRect(&sr, in_dst);
		TRect_Offset0(&sr);
		TGraphics_BitBlt(in_g, in_dst, in_src, &sr);
		return slim_false;
	}

	TRect_SetXYWH(&dr, in_dst->fX, in_dst->fY, 0, 0);

	/* draw lu/cu/ru blocks */
	if (in_y0 != 0) {
		/* lu */
		if (in_x0 != 0) {
			TRect_SetXYWH(&sr, 0, 0, in_x0, in_y0);
			TRect_SetRect(&dr, &sr);
			TRect_Offset(&dr, in_dst->fX, in_dst->fY);
			TGraphics_BitBlt(in_g, &dr, in_src, &sr);
			dr.fX += dr.fWidth;
		}
		/* cu */
		if (in_x0 != in_x1) {
			slim_int cnt, rest, w;

			w = in_x1 - in_x0;
			cnt = in_dst->fWidth - (in_x0 + (in_src->fWidth - in_x1));
			rest = cnt % w;
			cnt /= w;

			TRect_SetXYWH(&sr, in_x0, 0, w, in_y0);
			TRect_SetRect(&dr, &sr);
			TRect_Offset(&dr, in_dst->fX, in_dst->fY);

			if (cnt > 0) {
				TGraphics_BitBlt(in_g, &dr, in_src, &sr);
				dr.fWidth = in_dst->fWidth - (in_src->fWidth - in_x1 + in_x0);
				if (cnt > 1)
					skin_draw_tiling_horizontal(in_g, &dr, in_x1 - in_x0);
				dr.fX += cnt * w;
			}

			if (rest) {
				sr.fWidth = rest;
				dr.fWidth = rest;

				TGraphics_BitBlt(in_g, &dr, in_src, &sr);
				dr.fX += rest;
			}
		}

		/* ru */
		if (in_x1 != in_src->fWidth) {
			TRect_SetXYWH(&sr, in_x1, 0, in_src->fWidth - in_x1, in_y0);
			TRect_SetXYWH(&dr, dr.fX, dr.fY, in_dst->fX + in_dst->fWidth - dr.fX, in_y0);
			TGraphics_BitBlt(in_g, &dr, in_src, &sr);
		}
	}
	/* draw lc/cc/rc blocks */
	if (in_y0 != in_y1) {
		slim_int ycnt, yrest, y;
		slim_int xcnt, xrest;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
		y = 0;
#endif

		ycnt = in_dst->fHeight - (in_y0 + (in_src->fHeight - in_y1));
		yrest = ycnt % (in_y1 - in_y0);
		ycnt /= in_y1 - in_y0;
		if (in_x0 != in_x1) {
			xcnt = in_dst->fWidth - (in_x0 + (in_src->fWidth - in_x1));
			xrest = xcnt % (in_x1 - in_x0);
			xcnt /= in_x1 - in_x0;
		}

		if (ycnt) {
			/* lc */
			if (in_x0 != 0) {
				TRect_SetXYWH(&sr, 0, in_y0, in_x0, in_y1 - in_y0);
				TRect_SetRect(&dr, &sr);
				TRect_Offset(&dr, in_dst->fX, in_dst->fY);
				TGraphics_BitBlt(in_g, &dr, in_src, &sr);
				dr.fX += dr.fWidth;
			}
			/* cc */
			if (in_x0 != in_x1) {
				TRect_SetXYWH(&sr, in_x0, in_y0, in_x1 - in_x0, in_y1 - in_y0);
				TRect_SetRect(&dr, &sr);
				TRect_Offset(&dr, in_dst->fX, in_dst->fY);

				if (xcnt > 0) {
					TGraphics_BitBlt(in_g, &dr, in_src, &sr);
					dr.fWidth = in_dst->fWidth - (in_src->fWidth - in_x1 + in_x0);
					if (xcnt > 1)
						skin_draw_tiling_horizontal(in_g, &dr, in_x1 - in_x0);
					dr.fX += xcnt * (in_x1 - in_x0);
				}
				if (xrest) {
					sr.fWidth = xrest;
					dr.fWidth = xrest;

					TGraphics_BitBlt(in_g, &dr, in_src, &sr);
					dr.fX += xrest;
				}
			}

			/* rc */
			if (in_x1 != in_src->fWidth) {
				TRect_SetXYWH(&sr, in_x1, in_y0, in_src->fWidth - in_x1, in_y1 - in_y0);
				TRect_SetXYWH(&dr, dr.fX, dr.fY, in_dst->fX + in_dst->fWidth - dr.fX, in_y1 - in_y0);
				TGraphics_BitBlt(in_g, &dr, in_src, &sr);
			}

			if (ycnt > 1) {
				TRect_SetXYWH(&dr, in_dst->fX, in_dst->fY + in_y0, in_dst->fWidth, in_dst->fHeight - ((in_src->fHeight - in_y1) + in_y0));
				skin_draw_tiling_vertical(in_g, &dr, in_y1 - in_y0);
			}
			TRect_Offset(&dr, 0, ycnt * (in_y1 - in_y0));
			y = ycnt;
		}
		if (yrest) {
			/* lc */
			if (in_x0 != 0) {
				TRect_SetXYWH(&sr, 0, in_y0, in_x0, yrest);
				TRect_SetRect(&dr, &sr);
				TRect_Offset(&dr, in_dst->fX, in_dst->fY);
				TRect_Offset(&dr, 0, y * (in_y1 - in_y0));
				TGraphics_BitBlt(in_g, &dr, in_src, &sr);
				dr.fX += dr.fWidth;
			}
			/* cc */
			if (in_x0 != in_x1) {
				TRect_SetXYWH(&sr, in_x0, in_y0, in_x1 - in_x0, yrest);
				TRect_SetRect(&dr, &sr);
				TRect_Offset(&dr, in_dst->fX, in_dst->fY);
				TRect_Offset(&dr, 0, y * (in_y1 - in_y0));
				if (xcnt > 0) {
					TGraphics_BitBlt(in_g, &dr, in_src, &sr);
					dr.fWidth = in_dst->fWidth - (in_src->fWidth - in_x1 + in_x0);
					if (xcnt > 1)
						skin_draw_tiling_horizontal(in_g, &dr, in_x1 - in_x0);
					dr.fX += xcnt * (in_x1 - in_x0);
				}
				if (xrest) {
					sr.fWidth = xrest;
					dr.fWidth = xrest;

					TGraphics_BitBlt(in_g, &dr, in_src, &sr);
					dr.fX += xrest;
				}
			}

			/* rc */
			if (in_x1 != in_src->fWidth) {
				TRect_SetXYWH(&sr, in_x1, in_y0, in_src->fWidth - in_x1, yrest);
				TRect_SetXYWH(&dr, dr.fX, dr.fY, in_dst->fX + in_dst->fWidth - dr.fX, yrest);
				TGraphics_BitBlt(in_g, &dr, in_src, &sr);
			}
		}
	}
	/* draw ld/cd/rd blocks */
	if (in_y1 != in_src->fHeight) {
		slim_int y = in_dst->fHeight - (in_src->fHeight - in_y1);
		/* ld */
		if (in_x0 != 0) {
			TRect_SetXYWH(&sr, 0, in_y1, in_x0, in_src->fHeight - in_y1);
			TRect_SetRect(&dr, &sr);
			dr.fY = y;
			TRect_Offset(&dr, in_dst->fX, in_dst->fY);
			TGraphics_BitBlt(in_g, &dr, in_src, &sr);
			dr.fX += dr.fWidth;
		}
		/* cd */
		if (in_x0 != in_x1) {
			slim_int cnt, rest;

			cnt = in_dst->fWidth - (in_x0 + (in_src->fWidth - in_x1));
			rest = cnt % (in_x1 - in_x0);
			cnt /= in_x1 - in_x0;

			TRect_SetXYWH(&sr, in_x0, in_y1, in_x1 - in_x0, in_src->fHeight - in_y1);
			TRect_SetRect(&dr, &sr);
			dr.fY = y;
			TRect_Offset(&dr, in_dst->fX, in_dst->fY);
			if (cnt > 0) {
				TGraphics_BitBlt(in_g, &dr, in_src, &sr);
				dr.fWidth = in_dst->fWidth - (in_src->fWidth - in_x1 + in_x0);
				if (cnt > 1)
					skin_draw_tiling_horizontal(in_g, &dr, in_x1 - in_x0);
				dr.fX += cnt * (in_x1 - in_x0);
			}
			if (rest) {
				sr.fWidth = rest;
				dr.fWidth = rest;

				TGraphics_BitBlt(in_g, &dr, in_src, &sr);
				dr.fX += rest;
			}
		}

		/* rd */
		if (in_x1 != in_src->fWidth) {
			TRect_SetXYWH(&sr, in_x1, in_y1, in_src->fWidth - in_x1, in_src->fHeight - in_y1);
			TRect_SetXYWH(&dr, dr.fX, dr.fY, in_dst->fX + in_dst->fWidth - dr.fX, in_src->fHeight - in_y1);
			TGraphics_BitBlt(in_g, &dr, in_src, &sr);
		}
	}
	return slim_true;
}

slim_bool
skin_draw_part(TGraphics *in_g, TRect *in_dst, TSkinPart *in_part)
{
	TWWWPixelMap *pixmap;

	SLIM_ENTER(skin_draw_part);

	if (in_part->fPixelMap == slim_nil) {
		/* Ugh!: to keep backward compatibility */
		SLIM_ASSERT_MSG(slim_false, "Skin image is not found!");
		return slim_false;
	}
	pixmap = slim_handle_lock(in_part->fPixelMap);
	if (pixmap) {
		if (in_part->fX0 == 0 && in_part->fX1 == 0
			&& in_part->fY0 == 0 && in_part->fY1 == 0) {
			TRect r, sr;
			TRect_SetRect(&r, in_dst);
			r.fX += (in_dst->fWidth - pixmap->fWidth) / 2;
			r.fY += (in_dst->fHeight - pixmap->fHeight) / 2;
			if (r.fWidth > pixmap->fWidth)
				r.fWidth = pixmap->fWidth;
			if (r.fHeight > pixmap->fHeight)
				r.fHeight = pixmap->fHeight;
			TRect_SetRect(&sr, &r);
			TRect_Offset0(&sr);

			TGraphics_BitBlt(in_g, &r, pixmap, &sr);
		} else if (in_part->fX0 == in_part->fX1
				   || in_part->fY0 == in_part->fY1) {
			TRect sr;
			TRect_SetXYWH(&sr, 0, 0, pixmap->fWidth, pixmap->fHeight);

#ifdef USE_EXT_RESIZE
			TGraphics_StretchBlt(in_g, slim_nil, in_dst, pixmap, &sr);
#else /* USE_EXT_RESIZE */
			TGraphics_StretchBlt(in_g, in_dst, pixmap, &sr);
#endif /* USE_EXT_RESIZE */
		} else {
			if (pixmap->fWidth * pixmap->fHeight < WAVE_SKIN_MAX_OFFSCREEN_SIZE) {
				TScreen *s;
				TRect r;

				TRect_SetRect(&r, in_dst);
				TRect_Offset0(&r);

				s = TScreen_Offscreen_New(TGraphics_Screen(in_g), 0, &r);
				if (s) {
					TGraphics g;

					TScreen_CreateGraphics(s, &g);
					skin_tile_pixelmap_copy(&g, &r, pixmap, in_part->fX0, in_part->fX1, in_part->fY0, in_part->fY1);
					TGraphics_BitBlt(in_g, in_dst, TScreen_PixelMap(s), &r);
					TScreen_DisposeGraphics(s, &g);
					TScreen_Delete(s);
				}
			} else
				skin_tile_pixelmap(in_g, in_dst, pixmap, in_part->fX0, in_part->fX1, in_part->fY0, in_part->fY1);
		}
		slim_handle_unlock(in_part->fPixelMap);
	}
	return slim_true;
}

slim_bool
skin_part_check_transparent(TSkinPart *in_part, slim_int in_items)
{
	slim_int i;

	for (i = 0; i < in_items; i++) {
		if (in_part[i].fPixelMap) {
			slim_bool ok;
			TWWWPixelMap *pixmap = slim_handle_locate(in_part[i].fPixelMap);
			ok = TWWWPixelMap_IsAllOpaque(pixmap);
			slim_handle_unlocate(in_part[i].fPixelMap);
			if (!ok)
				return slim_true;
		}
	}
	return slim_false;
}

static slim_int
TSkinCache_Initialize(TSkinCache *in_cache)
{
	TOpaqueArray_Initialize(in_cache);

	return slim_true;
}

static slim_int
TSkinCache_Finalize(TSkinCache *in_cache)
{
	slim_int i, len;
	TSkinCacheItem *item;

	/* search the type */
	len = TSkinCache_Length(in_cache);
	for (i = 0; i < len; i++) {
		item = (TSkinCacheItem*)TSkinCache_GetItem(in_cache, TSkinCache_Nth(in_cache, i));
		if (item->fSkin)
			skin_dispose_parts(item->fSkinSize, item->fSkin);
		if (item->fStyle)
			DeleteStyle(item->fStyle);
	}
	TOpaqueArray_Finalize(in_cache);

	return slim_true;
}

static slim_int
TSkinCache_Load(TSkinCache *in_cache)
{
	slim_int id, n;
	TSkinCacheItem *item;
	TResourceChain *chain;

	item = slim_memory_zeroalloc(sizeof(TSkinCacheItem));
	n = 0;
	chain = waveResourceSystemChain();
	for (id = -1; /* nop */; /* nop */) {
		item->fID = id = TResourceChain_EnumItems(chain, WAVE_RESOURCE_TYPE_STYLE, id);
		if (id < 0)
			break;
		item->fStyle = GetStyle(item->fID, &item->fStyleSize);
		item->fSkin = skin_load_parts(item->fID, &item->fSkinSize);
		TSkinCache_Append(in_cache, (slim_opaque)item);
		n++;
	}

	return n;
}

static slim_bool
TSkinCache_Find(TSkinCache *in_cache, slim_int in_id, TSkinCacheItem *out_item)
{
	slim_int r, l, i, len;
	slim_bool bFound;
	TArrayVisit visit;
	TSkinCacheItem *item;

	/* search the type */
	len = TSkinCache_Length(in_cache);
	if (len == 0)
		return slim_false;
	r = len; l = -1; i = (r - l) / 2 + l;
	bFound = slim_false;
	TSkinCache_BeginVisit(in_cache, TSkinCache_First(in_cache), &visit);
	while (l + 1 < r) {
		item = (TSkinCacheItem*)TSkinCache_VisitAt(in_cache, TSkinCache_Nth(in_cache, i), &visit);
		if (item->fID == in_id) {
			bFound = slim_true;
			break;
		}
		if (item->fID > in_id)
			r = i;
		else /* if (item->fID < in_id) */
			l = i;
		i = (r - l) / 2 + l;
	}
	TSkinCache_EndVisit(in_cache, &visit);
	if (bFound == slim_false)
		return slim_false;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	(TSkinCacheItem*)TSkinCache_GetItem(in_cache, TSkinCache_Nth(in_cache, i));
#else
	out_item = (TSkinCacheItem*)TSkinCache_GetItem(in_cache, TSkinCache_Nth(in_cache, i));
#endif

	return slim_true;
}
