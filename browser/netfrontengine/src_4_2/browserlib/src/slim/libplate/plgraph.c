/*
	plgraph.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>

#ifdef SLIM_CONFIG_USE_PLATE

#define PLATE_CONFIG_LUMINANCE_THRESHOLD 70

#define PLATE_SQRTTABLE_SIZE (256)
#define PLATE_SQRTTABLE_DIV (1024)

SLIM_PRIVATE SLIM_ROM slim_word cPLPlate_SqrtTable[PLATE_SQRTTABLE_SIZE] = {
    0,  1024,  1448,  1774,  2048,  2290,  2508,  2709,  2896,  3072,  3238,  3396,  3547,  3692,  3831,  3966,
 4096,  4222,  4344,  4464,  4579,  4693,  4803,  4911,  5017,  5120,  5221,  5321,  5418,  5514,  5609,  5701,
 5793,  5882,  5971,  6058,  6144,  6229,  6312,  6395,  6476,  6557,  6636,  6715,  6792,  6869,  6945,  7020,
 7094,  7168,  7241,  7313,  7384,  7455,  7525,  7594,  7663,  7731,  7799,  7865,  7932,  7998,  8063,  8128,
 8192,  8256,  8319,  8382,  8444,  8506,  8567,  8628,  8689,  8749,  8809,  8868,  8927,  8986,  9044,  9102,
 9159,  9216,  9273,  9329,  9385,  9441,  9496,  9551,  9606,  9660,  9715,  9768,  9822,  9875,  9928,  9981,
10033, 10085, 10137, 10189, 10240, 10291, 10342, 10392, 10443, 10493, 10543, 10592, 10642, 10691, 10740, 10789,
10837, 10885, 10933, 10981, 11029, 11076, 11123, 11171, 11217, 11264, 11310, 11357, 11403, 11449, 11494, 11540,
11585, 11630, 11675, 11720, 11765, 11809, 11854, 11898, 11942, 11986, 12029, 12073, 12116, 12159, 12202, 12245,
12288, 12331, 12373, 12415, 12457, 12500, 12541, 12583, 12625, 12666, 12708, 12749, 12790, 12831, 12871, 12912,
12953, 12993, 13033, 13074, 13114, 13154, 13193, 13233, 13273, 13312, 13351, 13391, 13430, 13469, 13507, 13546,
13585, 13623, 13662, 13700, 13738, 13777, 13815, 13852, 13890, 13928, 13965, 14003, 14040, 14078, 14115, 14152,
14189, 14226, 14263, 14299, 14336, 14373, 14409, 14445, 14482, 14518, 14554, 14590, 14626, 14661, 14697, 14733,
14768, 14804, 14839, 14874, 14910, 14945, 14980, 15015, 15050, 15084, 15119, 15154, 15188, 15223, 15257, 15292,
15326, 15360, 15394, 15428, 15462, 15496, 15530, 15563, 15597, 15631, 15664, 15698, 15731, 15764, 15798, 15831,
15864, 15897, 15930, 15963, 15995, 16028, 16061, 16093, 16126, 16158, 16191, 16223, 16255, 16288, 16320, 16351
};

void
TPL_Graphics_Initialize(TPL *self)
{
}

void
TPL_Graphics_Finalize(TPL *self)
{
}

TPLDrawContext
TPLPlate_GetDrawContext(TPLPlate self, TRect *in_r)
{
	return (TPLDrawContext)PWSGetDrawContext((TAWSPane)self, in_r);
}

void
TPLPlate_ReleaseDrawContext(TPLPlate self, TPLDrawContext in_dc)
{
	PWSReleaseDrawContext((TAWSPane)self, (TAWSDrawContext)in_dc);
}

void
TPLPlate_FillRect(TPLPlate self, TPLDrawContext in_dc, TRect *in_r, TColor in_color)
{
	PWSFillRect((TAWSPane)self, (TAWSDrawContext)in_dc, in_r, in_color);
}

void 
TPLPlate_BitBlt(TPLPlate self, TPLDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_src_x, slim_int in_src_y, slim_int in_skin_type)
{
	TPL *pl;
	TRect src;

	pl = TPLPlate_GetPL(self);

	if (!TPL_IsEnableDrawMag(pl)) {
		PWSBitBlt(self, in_dc, in_pixmap, in_r, in_src_x, in_src_y);
		return;
	}

	if (in_skin_type < 0) {
		TPLPlate_DrawMagBitBlt(self, in_dc, in_pixmap, in_r, in_src_x, in_src_y);
		return;
	}

	TRect_SetXYWH(&src, in_src_x, in_src_y, in_r->fWidth, in_r->fHeight);
	TPLPlate_DrawMagSkinInjectionTilePixelMap(self, in_dc, in_pixmap, in_r, &src, slim_false, slim_false, in_skin_type);
}

void
TPLPlate_DrawImage(TPLPlate self, TPLDrawContext in_dc, TWWWImage in_image, TRect *in_r)
{
	TWWWPixelMap *pixmap;

	pixmap = TWWWImage_LockPixelMap(in_image, 0);
	TPLPlate_BitBlt(self, in_dc, pixmap, in_r, 0, 0, -1);
	TWWWImage_UnlockPixelMap(in_image, 0);
}

static void
TPLPlate_StretchBlt(TPLPlate self, TPLDrawContext in_dc, TWWWPixelMap *in_src, TRect *in_rect)
{
	TWWWPixelMap stretch_pixmap;
	TRect src_rect, rect;

	if (in_rect->fWidth <= 0 || in_rect->fHeight <= 0){
		return;
	}
	if (TPL_IsEnableDrawMag(TPLPlate_GetPL(self))) {
		TPLPlate_DrawMagBitBlt(self, in_dc, in_src, in_rect, 0, 0);
		return;
	}
	if (in_rect->fWidth == in_src->fWidth && in_rect->fHeight == in_src->fHeight) {
		PWSBitBlt((TAWSPane)self, (TAWSDrawContext)in_dc, in_src, in_rect, 0, 0);
		return;
	}
	TRect_SetXYWH(&src_rect, 0, 0, in_src->fWidth, in_src->fHeight);
	TRect_SetRect(&rect, in_rect);
	TRect_Offset0(&rect);
	TWWWPixelMap_Initialize(&stretch_pixmap, in_src->fPixelMapClassPool);
	TWWWPixelMap_SetType(&stretch_pixmap, in_src->fPixelMapType);
	TWWWPixelMap_SetSize(&stretch_pixmap, in_rect->fWidth, in_rect->fHeight);
	stretch_pixmap.fValidLines = stretch_pixmap.fHeight;
	if (TWWWPixelMap_Resize(in_src, in_rect->fWidth, in_rect->fHeight, &stretch_pixmap)){
		PWSBitBlt((TAWSPane)self, (TAWSDrawContext)in_dc, &stretch_pixmap, in_rect, 0, 0);
	}
	TWWWPixelMap_Finalize(&stretch_pixmap);
}

static void
TPLPlate_CenteringBlt(TPLPlate self, TPLDrawContext in_dc, TWWWPixelMap *in_src, TRect *in_rect)
{
	TRect rect, clip;
	slim_int top, left;

	left = (in_rect->fWidth - in_src->fWidth) / 2;
	top = (in_rect->fHeight - in_src->fHeight) / 2;
	TRect_SetXYWH(&rect, 0, 0, in_src->fWidth, in_src->fHeight);
	TRect_Offset(&rect, left + in_rect->fX, top + in_rect->fY);
	TRect_IntersectRect(&rect, in_rect, &clip);

	if (TPL_IsEnableDrawMag(TPLPlate_GetPL(self))) {
		TPLPlate_DrawMagBitBlt(self, in_dc, in_src, &clip, clip.fX - rect.fX, clip.fY - rect.fY);
	} else {
		PWSBitBlt((TAWSPane)self, (TAWSDrawContext)in_dc, in_src, &clip, clip.fX - rect.fX, clip.fY - rect.fY);
	}
}

static TWWWPixelMap *
PLPlate_GetCachedPixelMapPartial(TPLSkin in_skin, TRect *in_rect)
{
	TWWWPixelMap *pixmap;

	SLIM_ASSERT(TPLSkin_Cache_GetEnabled(in_skin));

	pixmap = TPLSkin_Cache_GetPixelMapPartial(in_skin, in_rect);
	if (!pixmap){
		if (TPLSkin_Cache_MakePixelMapPartial(in_skin, in_rect)){
			pixmap = TPLSkin_Cache_GetPixelMapPartial(in_skin, in_rect);
		}
	}
	return pixmap;
}

static TWWWPixelMap *
PLPlate_GetCachedPixelMapStretch(TPLSkin in_skin, slim_int in_width, slim_int in_height)
{
	TWWWPixelMap *pixmap;

	SLIM_ASSERT(TPLSkin_Cache_GetEnabled(in_skin));

	pixmap = TPLSkin_Cache_GetPixelMapStretch(in_skin, in_width, in_height);
	if (!pixmap){
		if (TPLSkin_Cache_MakePixelMapStretch(in_skin, in_width, in_height)){
			pixmap = TPLSkin_Cache_GetPixelMapStretch(in_skin, in_width, in_height);
		}
	}
	return pixmap;
}

static void
TPLPlate_DrawSeparateSkin(TPLPlate self, TPLDrawContext in_dc, TPLSkin in_skin, TRect *in_rect)
{
	TRect skin_rect, rect;
	TWWWPixelMap *pixmap, *cached_pixmap;
	slim_int corner_skin_width, corner_skin_height;
	slim_int overlap_cornerskin_width, overlap_cornerskin_height;
	slim_bool isdraw_hside, isdraw_vside;
	slim_bool isoverlap_cornerskin_h, isoverlap_cornerskin_v;
	slim_int overlap_half_width, overlap_half_height;
	slim_int x1, x2, y1, y2;
	slim_bool cache_enabled;

	SLIM_INT_UNINITIALIZE(overlap_half_width);
	SLIM_INT_UNINITIALIZE(overlap_half_height);

	SLIM_ASSERT(in_dc != slim_nil);
	SLIM_ASSERT(in_skin != slim_nil);
	SLIM_ASSERT(in_rect != slim_nil);

	pixmap = TPLSkin_GetPixelMap(in_skin);
	if (!pixmap){
		return;
	}

	TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_NORTH_WEST, &skin_rect);
	y1 = corner_skin_height = skin_rect.fHeight;
	x1 = corner_skin_width = skin_rect.fWidth;
	TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_SOUTH_WEST, &skin_rect);
	y2 = skin_rect.fY;
	corner_skin_height += skin_rect.fHeight;
	TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_NORTH_EAST, &skin_rect);
	x2 = skin_rect.fX;
	corner_skin_width += skin_rect.fWidth;

	cache_enabled = TPLSkin_Cache_GetEnabled(in_skin);

	/* Special Case */
	/* 6.6.3.2. put center of bound rect(with clipping) as original size */
	if (x1 == 0 && x2 == 0 && y1 == 0 && y2 == 0) {
		TPLPlate_CenteringBlt(self, in_dc, pixmap, in_rect);
		if (TPLSkin_GetCenterType(in_skin) == PWS_SKIN_CENTERTYPE_FILLRECT){
			/* TPLPlate_FillRect(self, in_dc, in_rect, TPLSkin_GetCenterColor(in_skin)); */
		}
		return;
	}
	/* 6.6.3.3. just stretch whole skin to bound rect */
	if ((x1 == x2 || y1 == y2) && (x1 != 0 && x2 != 0 && y1 != 0 && y2 != 0)) {
		switch (TPLSkin_GetCenterType(in_skin)){
		case PWS_SKIN_CENTERTYPE_DRAWSKIN:
			if (cache_enabled){
				cached_pixmap = PLPlate_GetCachedPixelMapStretch(in_skin, in_rect->fWidth, in_rect->fHeight);
				if (cached_pixmap){
					TPLPlate_DrawPixelMap(self, in_dc, cached_pixmap, in_rect);
				}else{
					TPLPlate_StretchBlt(self, in_dc, pixmap, in_rect);
				}
			}else{
				TPLPlate_StretchBlt(self, in_dc, pixmap, in_rect);
			}
			break;
		case PWS_SKIN_CENTERTYPE_FILLRECT:
			TPLPlate_FillRect(self, in_dc, in_rect, TPLSkin_GetCenterColor(in_skin));
			break;
		case PWS_SKIN_CENTERTYPE_NODRAW:
			/* DO NOTHING */
			break;
		default:
			SLIM_ASSERT(slim_false);
		}
		return;
	}

	/* Ugh!: It doesn't operate in the skin divided into asymmetry. */
	isoverlap_cornerskin_h = isoverlap_cornerskin_v = slim_false;
	overlap_cornerskin_width = corner_skin_width - in_rect->fWidth;
	if (overlap_cornerskin_width >= 0) {
		isdraw_hside = slim_false;
		if (overlap_cornerskin_width != 0) {
			isoverlap_cornerskin_h = slim_true;
			overlap_half_width = overlap_cornerskin_width / 2;
			cache_enabled = slim_false;
		}
	} else {
		isdraw_hside = slim_true;
		overlap_cornerskin_width = 0;
	}
	overlap_cornerskin_height = corner_skin_height - in_rect->fHeight;
	if (overlap_cornerskin_height >= 0) {
		isdraw_vside = slim_false;
		if (overlap_cornerskin_height != 0) {
			isoverlap_cornerskin_v = slim_true;
			overlap_half_height = overlap_cornerskin_height / 2;
			cache_enabled = slim_false;
		}
	} else {
		isdraw_vside = slim_true;
		overlap_cornerskin_height = 0;
	}
	if (isdraw_hside && isdraw_vside) {
		/* CENTER */
		TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_CENTER, &skin_rect);
		TPLSkin_GetDestRect(in_skin, PLATE_SKIN_POSITION_CENTER, in_rect, &rect);
		switch (TPLSkin_GetCenterType(in_skin)){
		case PWS_SKIN_CENTERTYPE_DRAWSKIN:
			if (cache_enabled){
				cached_pixmap = PLPlate_GetCachedPixelMapPartial(in_skin, &skin_rect);
				if (cached_pixmap){
					TPLPlate_TilePixelMap(self, in_dc, cached_pixmap, &rect, 0, 0, slim_true, slim_true);
				}else{
					TPLPlate_InjectionTilePixelMap(self, in_dc, pixmap, &rect, &skin_rect, slim_true, slim_true, PLATE_SKIN_POSITION_CENTER);
				}
			}else{
				TPLPlate_InjectionTilePixelMap(self, in_dc, pixmap, &rect, &skin_rect, slim_true, slim_true, PLATE_SKIN_POSITION_CENTER);
			}
			break;
		case PWS_SKIN_CENTERTYPE_FILLRECT:
			TPLPlate_FillRect(self, in_dc, &rect, TPLSkin_GetCenterColor(in_skin));
			break;
		case PWS_SKIN_CENTERTYPE_NODRAW:
			/* DO NOTHING */
			break;
		default:
			SLIM_ASSERT(slim_false);
		}
	}
	/* NW */
	TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_NORTH_WEST, &skin_rect);
	TPLSkin_GetDestRect(in_skin, PLATE_SKIN_POSITION_NORTH_WEST, in_rect, &rect);
	if (isoverlap_cornerskin_h) {
		rect.fWidth -= overlap_half_width;
	}
	if (isoverlap_cornerskin_v) {
		rect.fHeight -= overlap_half_height;
	}
	TPLPlate_DrawPixelMapXY(self, in_dc, pixmap, &rect, skin_rect.fX, skin_rect.fY, PLATE_SKIN_POSITION_NORTH_WEST);
	/* N */
	if (isdraw_hside){
		TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_NORTH, &skin_rect);
		TPLSkin_GetDestRect(in_skin, PLATE_SKIN_POSITION_NORTH, in_rect, &rect);
		if (isoverlap_cornerskin_v) {
			rect.fHeight -= overlap_half_height;
		}
		if (cache_enabled){
			cached_pixmap = PLPlate_GetCachedPixelMapPartial(in_skin, &skin_rect);
			if (cached_pixmap){
				TPLPlate_TilePixelMap(self, in_dc, cached_pixmap, &rect, 0, 0, slim_true, slim_true);
			}else{
				TPLPlate_InjectionTilePixelMap(self, in_dc, pixmap, &rect, &skin_rect, slim_true, slim_true, PLATE_SKIN_POSITION_NORTH);
			}
		}else{
			TPLPlate_InjectionTilePixelMap(self, in_dc, pixmap, &rect, &skin_rect, slim_true, slim_true, PLATE_SKIN_POSITION_NORTH);
		}
	}
	/* W */
	if (isdraw_vside){
		TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_WEST, &skin_rect);
		TPLSkin_GetDestRect(in_skin, PLATE_SKIN_POSITION_WEST, in_rect, &rect);
		if (isoverlap_cornerskin_h) {
			rect.fWidth -= overlap_half_width;
		}
		if (cache_enabled){
			cached_pixmap = PLPlate_GetCachedPixelMapPartial(in_skin, &skin_rect);
			if (cached_pixmap){
				TPLPlate_TilePixelMap(self, in_dc, cached_pixmap, &rect, 0, 0, slim_true, slim_true);
			}else{
				TPLPlate_InjectionTilePixelMap(self, in_dc, pixmap, &rect, &skin_rect, slim_true, slim_true, PLATE_SKIN_POSITION_WEST);
			}
		}else{
			TPLPlate_InjectionTilePixelMap(self, in_dc, pixmap, &rect, &skin_rect, slim_true, slim_true, PLATE_SKIN_POSITION_WEST);
		}
	}
	/* NE */
	TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_NORTH_EAST, &skin_rect);
	TPLSkin_GetDestRect(in_skin, PLATE_SKIN_POSITION_NORTH_EAST, in_rect, &rect);
	if (isoverlap_cornerskin_h) {
		skin_rect.fX += overlap_cornerskin_width - overlap_half_width;
		skin_rect.fWidth -= overlap_cornerskin_width - overlap_half_width;
		rect.fX += overlap_cornerskin_width - overlap_half_width;
		rect.fWidth -= overlap_cornerskin_width - overlap_half_width;
	}
	if (isoverlap_cornerskin_v) {
		rect.fHeight -= overlap_half_height;
	}
	TPLPlate_DrawPixelMapXY(self, in_dc, pixmap, &rect, skin_rect.fX, skin_rect.fY, PLATE_SKIN_POSITION_NORTH_EAST);
	/* SW */
	TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_SOUTH_WEST, &skin_rect);
	TPLSkin_GetDestRect(in_skin, PLATE_SKIN_POSITION_SOUTH_WEST, in_rect, &rect);
	if (isoverlap_cornerskin_h) {
		rect.fWidth -= overlap_half_width;
	}
	if (isoverlap_cornerskin_v) {
		skin_rect.fY += overlap_cornerskin_height - overlap_half_height;
		skin_rect.fHeight -= overlap_cornerskin_height - overlap_half_height;
		rect.fY += overlap_cornerskin_height - overlap_half_height;
		rect.fHeight -= overlap_cornerskin_height - overlap_half_height;
	}
	TPLPlate_DrawPixelMapXY(self, in_dc, pixmap, &rect, skin_rect.fX, skin_rect.fY, PLATE_SKIN_POSITION_SOUTH_WEST);
	/* E */
	if (isdraw_vside){
		TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_EAST, &skin_rect);
		TPLSkin_GetDestRect(in_skin, PLATE_SKIN_POSITION_EAST, in_rect, &rect);
		if (isoverlap_cornerskin_h) {
			skin_rect.fX += overlap_cornerskin_width - overlap_half_width;
			skin_rect.fWidth -= overlap_cornerskin_width - overlap_half_width;
			rect.fX += overlap_cornerskin_width - overlap_half_width;
			rect.fWidth -= overlap_cornerskin_width - overlap_half_width;
		}
		if (cache_enabled){
			cached_pixmap = PLPlate_GetCachedPixelMapPartial(in_skin, &skin_rect);
			if (cached_pixmap){
				TPLPlate_TilePixelMap(self, in_dc, cached_pixmap, &rect, 0, 0, slim_true, slim_true);
			}else{
				TPLPlate_InjectionTilePixelMap(self, in_dc, pixmap, &rect, &skin_rect, slim_true, slim_true, PLATE_SKIN_POSITION_EAST);
			}
		} else {
			TPLPlate_InjectionTilePixelMap(self, in_dc, pixmap, &rect, &skin_rect, slim_true, slim_true, PLATE_SKIN_POSITION_EAST);
		}
	}
	/* S */
	if (isdraw_hside){
		TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_SOUTH, &skin_rect);
		TPLSkin_GetDestRect(in_skin, PLATE_SKIN_POSITION_SOUTH, in_rect, &rect);
		if (isoverlap_cornerskin_v) {
			skin_rect.fY += overlap_cornerskin_height - overlap_half_height;
			skin_rect.fHeight -= overlap_cornerskin_height - overlap_half_height;
			rect.fY += overlap_cornerskin_height - overlap_half_height;
			rect.fHeight -= overlap_cornerskin_height - overlap_half_height;
		}
		if (cache_enabled){
			cached_pixmap = PLPlate_GetCachedPixelMapPartial(in_skin, &skin_rect);
			if (cached_pixmap){
				TPLPlate_TilePixelMap(self, in_dc, cached_pixmap, &rect, 0, 0, slim_true, slim_true);
			}else{
				TPLPlate_InjectionTilePixelMap(self, in_dc, pixmap, &rect, &skin_rect, slim_true, slim_true, PLATE_SKIN_POSITION_SOUTH);
			}
		}else{
			TPLPlate_InjectionTilePixelMap(self, in_dc, pixmap, &rect, &skin_rect, slim_true, slim_true, PLATE_SKIN_POSITION_SOUTH);
		}
	}
	/* SE */
	TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_SOUTH_EAST, &skin_rect);
	TPLSkin_GetDestRect(in_skin, PLATE_SKIN_POSITION_SOUTH_EAST, in_rect, &rect);
	if (isoverlap_cornerskin_h) {
		skin_rect.fX += overlap_cornerskin_width - overlap_half_width;
		skin_rect.fWidth -= overlap_cornerskin_width - overlap_half_width;
		rect.fX += overlap_cornerskin_width - overlap_half_width;
		rect.fWidth -= overlap_cornerskin_width - overlap_half_width;
	}
	if (isoverlap_cornerskin_v) {
		skin_rect.fY += overlap_cornerskin_height - overlap_half_height;
		skin_rect.fHeight -= overlap_cornerskin_height - overlap_half_height;
		rect.fY += overlap_cornerskin_height - overlap_half_height;
		rect.fHeight -= overlap_cornerskin_height - overlap_half_height;
	}
	TPLPlate_DrawPixelMapXY(self, in_dc, pixmap, &rect, skin_rect.fX, skin_rect.fY, PLATE_SKIN_POSITION_SOUTH_EAST);
}

void
TPLPlate_DrawSkin(TPLPlate self, TPLDrawContext in_dc, TPLSkin in_skin, TRect *in_rect)
{
	TWWWPixelMap *pixmap, *cached_pixmap;
	slim_bool cache_enabled;
	slim_int skin_type;

	SLIM_ASSERT(in_skin);
	SLIM_ASSERT(in_rect);

	skin_type = TPLSkin_GetType(in_skin);
	pixmap = TPLSkin_GetPixelMap(in_skin);
	cache_enabled = TPLSkin_Cache_GetEnabled(in_skin);

	SLIM_ASSERT(skin_type == PLATE_SKIN_TYPE_NORMAL
				|| skin_type == PLATE_SKIN_TYPE_SEPARATE
				|| skin_type == PLATE_SKIN_TYPE_TILE
				|| skin_type == PLATE_SKIN_TYPE_STRETCH
				|| skin_type == PLATE_SKIN_TYPE_CENTER);
	switch (skin_type){
	case PLATE_SKIN_TYPE_NORMAL:
		TPLPlate_DrawPixelMap(self, in_dc, pixmap, in_rect);
		break;
	case PLATE_SKIN_TYPE_SEPARATE:
		TPLPlate_DrawSeparateSkin(self, in_dc, in_skin, in_rect);
		break;
	case PLATE_SKIN_TYPE_TILE:
		TPLPlate_TilePixelMap(self, in_dc, pixmap, in_rect, 0, 0, slim_true, slim_true);
		break;
	case PLATE_SKIN_TYPE_STRETCH:
		if (cache_enabled){
			cached_pixmap = PLPlate_GetCachedPixelMapStretch(in_skin, in_rect->fWidth, in_rect->fHeight);
			if (cached_pixmap){
				TPLPlate_DrawPixelMap(self, in_dc, cached_pixmap, in_rect);
			}else{
				TPLPlate_StretchBlt(self, in_dc, pixmap, in_rect);
			}
		}else{
			TPLPlate_StretchBlt(self, in_dc, pixmap, in_rect);			
		}
		break;
	case PLATE_SKIN_TYPE_CENTER:
		TPLPlate_CenteringBlt(self, in_dc, pixmap, in_rect);
		break;
	}
}

void
TPLPlate_DrawBorder(TPLPlate self, TPLDrawContext in_dc, TRect *in_outer_rect, TRect *in_inner_rect, TColor in_base_color, slim_int in_border_type)
{
	TColor color[SLIM_STYLE_EDGES];
	slim_int style[SLIM_STYLE_EDGES];

	style[SLIM_STYLE_TOP] = style[SLIM_STYLE_RIGHT] = style[SLIM_STYLE_BOTTOM] = style[SLIM_STYLE_LEFT] = in_border_type;
	color[SLIM_STYLE_TOP] = color[SLIM_STYLE_RIGHT] = color[SLIM_STYLE_BOTTOM] = color[SLIM_STYLE_LEFT] = in_base_color;
	PWSDrawBorder((TAWSPane)self, in_dc, in_outer_rect, in_inner_rect, color, style);
}

void
TPLPlate_TilePixelMap(TPLPlate self, TPLDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y)
{
	if (TPL_IsEnableDrawMag(TPLPlate_GetPL(self))) {
		TBrowserPane_DrawMagTilePixelMap(TPLPane_GetBrowserPane(self), in_dc, in_pixmap, in_pixmap->fPixelMapType, in_r, in_pos_x, in_pos_y, in_repeat_x, in_repeat_y, 0, 0, slim_nil);
		return;
	}
	PWSTilePixelMap((TAWSPane)self, (TAWSDrawContext)in_dc, in_pixmap, in_r, in_pos_x, in_pos_y, in_repeat_x, in_repeat_y);
}

void
TPLPlate_InjectionTilePixelMapX(TPLPlate self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_dest_r, TRect *in_src_r, slim_bool in_repeat_x, slim_bool in_repeat_y)
{
	TRect r, dest_clipped_r, bound_r;
	slim_int x_tail, y_tail;
#ifdef STB_PATCHES_245
	TPL *pl;
#endif
	
	SLIM_ASSERT(in_pixmap->fWidth > 0 && in_pixmap->fHeight > 0);
	if (in_dest_r->fWidth <= 0 || in_dest_r->fHeight <= 0){
		return;
	}
	if (in_src_r->fWidth <= 0 || in_src_r->fHeight <= 0){
		return;
	}
	r.fWidth = in_src_r->fWidth;
	r.fHeight = in_src_r->fHeight;
	x_tail = in_dest_r->fX + in_dest_r->fWidth;
	y_tail = in_dest_r->fY + in_dest_r->fHeight;
	TPLPlate_GetBoundRect(self,&bound_r);

#ifdef STB_PATCHES_245	
	pl = TPLPlate_GetPL(self);
	if(TPL_IsEnableDrawMag(pl)){
		TPL_CalcDrawMagRect(pl, &bound_r, &bound_r);
	}
#endif

	for (r.fY = in_dest_r->fY; r.fY < y_tail; r.fY += r.fHeight){
		for (r.fX = in_dest_r->fX; r.fX < x_tail; r.fX += r.fWidth){
			if (TRect_IntersectRect(&r, in_dest_r, &dest_clipped_r)){
				SLIM_ASSERT(dest_clipped_r.fX == r.fX && dest_clipped_r.fY == r.fY);
				PWSBitBlt((TAWSPane)self, (TAWSDrawContext)in_dc, in_pixmap,
						  &dest_clipped_r, in_src_r->fX, in_src_r->fY);
			}
			if (!in_repeat_x || r.fX > bound_r.fWidth + bound_r.fX){
				break;
			}
		}
		if (!in_repeat_y || r.fY > bound_r.fY + bound_r.fHeight){
			break;
		}
	}
}

void
TPLPlate_InjectionTilePixelMap(TPLPlate self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_dest_r, TRect *in_src_r, slim_bool in_repeat_x, slim_bool in_repeat_y, slim_int in_skin_type)
{

	TPL *pl;
	pl = TPLPlate_GetPL(self);

	if (in_dest_r->fWidth <= 0 || in_dest_r->fHeight <= 0){
		return;
	}
	if (in_src_r->fWidth <= 0 || in_src_r->fHeight <= 0){
		return;
	}

	if (!TPL_IsEnableDrawMag(pl)) {
		TPLPlate_InjectionTilePixelMapX(self, in_dc, in_pixmap, in_dest_r, in_src_r, in_repeat_x, in_repeat_y);
		return;
	}
	TPLPlate_DrawMagSkinInjectionTilePixelMap(self, in_dc, in_pixmap, in_dest_r, in_src_r, in_repeat_x, in_repeat_y, in_skin_type);
}

void
TPLPlate_TileImage(TPLPlate self, TPLDrawContext in_dc, TWWWImage in_image, TRect *in_r)
{
	TWWWPixelMap *pixmap;

	pixmap = TWWWImage_LockPixelMap(in_image, 0);
	TPLPlate_TilePixelMap(self, in_dc, pixmap, in_r, 0, 0, slim_true, slim_true);
	TWWWImage_UnlockPixelMap(in_image, 0);
}

static slim_int
PLPlate_CalcSqrt(slim_int in_number)
{
	slim_int s, t, i;

	if (in_number < 0) {
		SLIM_ASSERT(slim_false);
		return 0;
	}
	if (in_number <= 1) {
		return in_number;
	}

	/* Newton-Raphson method */
	s = 1;
	t = in_number;
	i = 0;
	while (s < t) {
		s <<= 1;
		t >>= 1;
	}
	do {
		t = s;
		s = (s + in_number / s) >> 1;
		i++;
	} while (s < t && i < 10);

  return t;
}

static slim_int
PLPlate_GetSqrtFromTable(slim_int in_number)
{
	if (in_number < 0 || in_number >= PLATE_SQRTTABLE_SIZE) {
		SLIM_ASSERT(slim_false);
		return 0;
	}
	return (slim_int)cPLPlate_SqrtTable[in_number] / PLATE_SQRTTABLE_DIV;
}

static slim_int
PLPlate_Sqrt(slim_int in_number)
{
	if (in_number < 0) {
		SLIM_ASSERT(slim_false);
		return 0;
	}
	if (in_number < PLATE_SQRTTABLE_SIZE) {
		return PLPlate_GetSqrtFromTable(in_number);
	}

	return PLPlate_CalcSqrt(in_number);
}

void
TPLPlate_FillCircle(TPLPlate self, TPLDrawContext in_dc,
					slim_int in_center_x, slim_int in_center_y,
					slim_int in_radius, slim_int in_scanline_width, TColor in_color)
{
	TRect rect;
	TRect clip_rect;
	TRect whole_rect;
	slim_int line_length;
	slim_int radius_x_radius;
	slim_int scanline_y;
	slim_int num;

	/*
	 *           **        <- scanline_y
	 *       *---------*    <- scanline_y+in_scanline_width
	 *      *-----------*   <- ...
	 *      *-----------*
	 *      *-----------*
	 *       *---------*
	 *           **
	 *
	 * x^2 + y^2 = r^2
	 *  ->  x = sqrt(r^2 - y^2)
	 */

	PWSGetClipRect(self, in_dc, &clip_rect);

	TRect_SetXYXY(&whole_rect,
				  in_center_x - in_radius,
				  in_center_y - in_radius,
				  in_center_x + in_radius,
				  in_center_y + in_radius);

	radius_x_radius = in_radius * in_radius;
	for (scanline_y = -in_radius; scanline_y < in_radius; scanline_y += in_scanline_width) {
		TRect_SetRect(&rect, &whole_rect);
		rect.fY = in_center_y + scanline_y;
		rect.fHeight = in_scanline_width;
		if (TRect_IntersectRect(&clip_rect, &rect, slim_nil)){
			num = radius_x_radius - (scanline_y * scanline_y);
			SLIM_ASSERT(num >= 0);
			line_length = PLPlate_Sqrt(num);
			SLIM_ASSERT(line_length >= 0);
			TRect_SetXYWH(&rect,
						  in_center_x - line_length,
						  in_center_y + scanline_y,
						  line_length * 2,
						  in_scanline_width);
			PWSFillRect(self, in_dc, &rect, in_color);
		}else{
			if ((clip_rect.fY + clip_rect.fHeight) < (in_center_y + scanline_y)){
				break;
			}
		}
	}
}

void
PLPlate_InjectionTilePixelMapToPixelMap(TWWWPixelMap *out_pixmap, TWWWPixelMap *in_pixmap,
										TRect *in_dest_r, TRect *in_src_r,
										slim_bool in_repeat_x, slim_bool in_repeat_y)
{
	TRect r, dest_clipped_r;
	slim_int x_tail, y_tail;

	SLIM_ASSERT(in_pixmap->fWidth > 0 && in_pixmap->fHeight > 0);
	SLIM_ASSERT(in_src_r->fWidth > 0 && in_src_r->fHeight > 0);
	if (in_dest_r->fWidth <= 0 || in_dest_r->fHeight <= 0){
		return;
	}
	if (in_src_r->fWidth <= 0 || in_src_r->fHeight <= 0){
		return;
	}
	r.fWidth = in_src_r->fWidth;
	r.fHeight = in_src_r->fHeight;
	x_tail = in_dest_r->fX + in_dest_r->fWidth;
	y_tail = in_dest_r->fY + in_dest_r->fHeight;
	for (r.fY = in_dest_r->fY; r.fY < y_tail; r.fY += r.fHeight){
		for (r.fX = in_dest_r->fX; r.fX < x_tail; r.fX += r.fWidth){
			if (TRect_IntersectRect(&r, in_dest_r, &dest_clipped_r)){
				SLIM_ASSERT(dest_clipped_r.fX == r.fX && dest_clipped_r.fY == r.fY);
				TWWWPixelMap_BitBltToSameType(in_pixmap, in_src_r->fX, in_src_r->fY, out_pixmap, &dest_clipped_r);
			}
			if (!in_repeat_x){
				break;
			}
		}
		if (!in_repeat_y){
			break;
		}
	}
}

slim_int
PLPlate_GetPixelMapSameType(TWWWPixelMap *in_pixmap)
{
	slim_int pixmap_type;

	switch (in_pixmap->fPixelMapType){
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
		pixmap_type = SLIM_WWWPIXMAP_RGB32;
		break;
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB16:
		pixmap_type = SLIM_WWWPIXMAP_RGB16;
		break;
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
	case SLIM_WWWPIXMAP_RGB16_RE:
		pixmap_type = SLIM_WWWPIXMAP_RGB16_RE;
		break;
	case SLIM_WWWPIXMAP_ARGB16:
		pixmap_type = SLIM_WWWPIXMAP_ARGB16;
		break;
	case SLIM_WWWPIXMAP_RGAB16:
		pixmap_type = SLIM_WWWPIXMAP_RGAB16;
		break;
		
#ifdef ASE_SLIM_CONFIG_USE_ARGB4444_PIXELMAP_CLASS
	case SLIM_WWWPIXMAP_ARGB12:
		pixmap_type = SLIM_WWWPIXMAP_ARGB12;
		break;
#endif

	case SLIM_WWWPIXMAP_RGB12MASK:
	case SLIM_WWWPIXMAP_RGB12:
		pixmap_type = SLIM_WWWPIXMAP_RGB12;
		break;
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
	case SLIM_WWWPIXMAP_SPECIAL32:
		pixmap_type = SLIM_WWWPIXMAP_SPECIAL32;
		break;
	case SLIM_WWWPIXMAP_SPECIAL16MASK:
	case SLIM_WWWPIXMAP_SPECIAL16:
		pixmap_type = SLIM_WWWPIXMAP_SPECIAL16;
		break;
	default:
		SLIM_ASSERT_MSG(slim_false, "Invalid PixelMapType!");
		pixmap_type = in_pixmap->fPixelMapType;
	}
	return pixmap_type;
}

/* -- color operation */

void
PLPlate_Calc3DColor(TColor in_base, slim_bool in_raise, TColor *out_lt, TColor *out_rb)
{
	slim_int r, g, b;
	slim_int rb, rd, gb, gd, bb, bd;

	r = SLIM_ROUNDDOWN(SLIM_COLOR_PEEK_RED(in_base) + 26, 51);
	if (r == 255 || r == 0) {
		rb = 204;
		rd = 102;
	} else {
		rb = r + 51;
		rd = r - 51;
	}
	g = SLIM_ROUNDDOWN(SLIM_COLOR_PEEK_GREEN(in_base) + 26, 51);
	if (g == 255 || g == 0) {
		gb = 204;
		gd = 102;
	} else {
		gb = g + 51;
		gd = g - 51;
	}
	b = SLIM_ROUNDDOWN(SLIM_COLOR_PEEK_BLUE(in_base) + 26, 51);
	if (b == 255 || b == 0) {
		bb = 204;
		bd = 102;
	} else {
		bb = b + 51;
		bd = b - 51;
	}
	if (in_raise) {
		*out_lt = SLIM_COLOR_RGB(rb, gb, bb);
		*out_rb = SLIM_COLOR_RGB(rd, gd, bd);
	} else {
		*out_lt = SLIM_COLOR_RGB(rd, gd, bd);
		*out_rb = SLIM_COLOR_RGB(rb, gb, bb);
	}
}

TColor
PLPlate_AdjustColorRGB(TColor in_color, slim_int in_r, slim_int in_g, slim_int in_b)
{
	slim_int r, g, b;
	
	r = SLIM_COLOR_PEEK_RED(in_color) + in_r;
	if (r < 0){
		r = 0;
	}
	if (r > 255){
		r = 255;
	}
	
	g = SLIM_COLOR_PEEK_GREEN(in_color) + in_g;
	if (g < 0){
		g = 0;
	}
	if (g > 255){
		g = 255;
	}
	
	b = SLIM_COLOR_PEEK_BLUE(in_color) + in_b;
	if (b < 0){
		b = 0;
	}
	if (b > 255){
		b = 255;
	}
	
	return SLIM_COLOR_RGB(r, g, b);
}

TColor
PLPlate_AdjustColor(TColor in_color, slim_int in_adjust)
{
	return PLPlate_AdjustColorRGB(in_color, in_adjust, in_adjust, in_adjust);
}

TColor
PLPlate_InvertColor(TColor in_color)
{
	return SLIM_COLOR_RGB(0xff-SLIM_COLOR_PEEK_RED(in_color), 0xff-SLIM_COLOR_PEEK_GREEN(in_color), 0xff-SLIM_COLOR_PEEK_BLUE(in_color));
}

TColor
PLPlate_CalcTextColor(TColor in_fg_color, TColor in_bg_color)
{
	TColor text_color;
	slim_int text_r, text_g, text_b, text_luminance;
	slim_int bg_r, bg_g, bg_b, bg_luminance;
	slim_int threshold;

	/* this code is derived from slim_editor_draw.c:TPageEditor_GetTextColor */

	text_color = in_fg_color;
	threshold = PLATE_CONFIG_LUMINANCE_THRESHOLD; /* 0-755 */
	if (threshold > 0 && text_color != SLIM_COLOR_TRANSPARENT) {
		/* compute luminance component (cf. http://www.w3.org/TR/AERT#color-contrast) */
		SLIM_ASSERT(SLIM_COLOR_PEEK_ALPHA(text_color) == SLIM_COLOR_ALPHA_OPAQUE);
		bg_r = SLIM_COLOR_PEEK_RED(in_bg_color);
		bg_g = SLIM_COLOR_PEEK_GREEN(in_bg_color);
		bg_b = SLIM_COLOR_PEEK_BLUE(in_bg_color);
		bg_luminance = (bg_r * 299 + bg_g * 587 + bg_b * 114) / 1000;
		text_r = SLIM_COLOR_PEEK_RED(text_color);
		text_g = SLIM_COLOR_PEEK_GREEN(text_color);
		text_b = SLIM_COLOR_PEEK_BLUE(text_color);
		text_luminance = (text_r * 299 + text_g * 587 + text_b * 114) / 1000;
		if (SLIM_ABS(text_luminance - bg_luminance) < threshold) {
			text_color = bg_luminance < 125 ? SLIM_COLOR_WHITE : SLIM_COLOR_BLACK;
		}
	}
	return text_color;
}

/* background colors */
static TColor
PLPlate_CalcFocusedBackgroundColor(TColor in_bg_color)
{
	return PLPlate_AdjustColorRGB(in_bg_color, -60, -60, 40);
}

/* text colors */

TColor
PLPlate_CalcDisabledTextColorByBackgroundColor(TColor in_bg_color)
{
	return PLPlate_AdjustColorRGB(in_bg_color, -40, -40, -40);
}

TColor
PLPlate_CalcFocusedTextColorByBackgroundColor(TColor in_bg_color)
{
	TColor focus_bg_color;
	TColor focus_fg_color;

	focus_bg_color = PLPlate_CalcFocusedBackgroundColor(in_bg_color);
	focus_fg_color = SLIM_COLOR_WHITE;
	return PLPlate_CalcTextColor(focus_fg_color, focus_bg_color);
}

TColor
PLPlate_CalcSelectedTextColorByBackgroundColor(TColor in_bg_color)
{
	return PLPlate_CalcFocusedTextColorByBackgroundColor(in_bg_color);
}
#endif
