/*
	slim_pmaker_smil_transition.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_SMIL

/* extern */
extern slim_pix TPageEditor_ParaFromElement(TPageEditor *self, slim_pix in_element_pix);


#define SLIM_CONFIG_SMIL_DISSOLVE
/* #define SLIM_CONFIG_SMIL_COLOR_RGAB16 */

#define TSMILPageMaker_TransitionInterval(self) 10
#define TSMILPageMaker_TransitionDecodeInterval(self) 1

static slim_bool TSMILPageMaker_PrepareDummyPage(TSMILPageMaker *self, TTransitionImageCtx *in_ctx, TSMILBox *in_box, slim_int in_width, slim_int in_height, slim_int in_type);
static slim_bool TPageDepot_PageImageInitPixmapTransp(TPageDepot *self, slim_int in_width, slim_int in_height, TPageImage *in_page_image, slim_int in_type);
static slim_bool TSMILPageMaker_ImageCtxNewDummyPageImage(TSMILPageMaker *self, slim_pix in_element_pix, slim_pix in_outline_pix, TSMILBox *in_box);
static void TTransitionImageCtx_Finalize(TTransitionCtx *in_ctx, TSMILPageMaker *in_maker);
void TransitionOneCore(slim_int in_type, slim_int in_subtype, TColor in_fadeColor, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region);
static slim_bool TSMILPageMaker_TransitionImageCtxEditorImageReady(TSMILPageMaker *self, TTransitionImageCtx *in_ctx, TSMILBox *in_box);
static slim_int TSMILPageMaker_Transition(TSMILPageMaker *self, slim_pix in_pix, TTransitionCtx *in_ctx);
static void TSMILPageMaker_TransitionCtxFinalize(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
void TSMILPageMaker_PeekTypeSubType(TSMILPageMaker *self, TTransitionCtx *in_ctx, slim_int *out_type, slim_int *out_subtype);
void TSMILPageMaker_PeekFadeColor(TSMILPageMaker *self, TTransitionCtx *in_ctx, TColor *out_fadeColor);
static slim_int TWWWImage_Type(TWWWImage in_image);
typedef void (*TransitionOneCoreProc)(TColor in_fadeColor, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region);
static void TransitionOneProc_Find(slim_int in_type, slim_int in_subtype, TransitionOneProc *out_proc, slim_bool in_transinp);
static void TSMILPageMaker_TransitionPeekTypeSubType(TSMILPageMaker *self, slim_pix in_trans_pix, slim_int *out_type, slim_int *out_subtype);



static SLIM_ROM slim_fixed_point SLIM_FIXED_POINT_TABLE_TAN[] = {
	0, 	4, 	8, 	12, 	16, 	20, 	24, 	28, 	32, 	36, 	40, 	44, 	48, 	52, 	56, 	61, 	65, 	69, 	73, 	78, 	82, 	87, 	91, 	96, 	100, 	105, 	110, 	114, 	119, 	124, 	129, 	134, 	139, 	145, 	150, 	155, 	161, 	167, 	172, 	178, 	184, 	190, 	197, 	203, 	210, 	217, 	224, 	231, 	238, 	246, 	254, 	262, 	270, 	279, 	287, 	297, 	306, 	316, 	326, 	337, 	348, 	360, 	372, 	385, 	398, 	413, 	427, 	443, 	459, 	477, 	495, 	515, 	536, 	558, 	582, 	607, 	635, 	665, 	697, 	732, 	771, 	813, 	860, 	912, 	970, 	1035, 	1110, 	1195, 	1293, 	1408, 	1545, 	1711, 	1915, 	2173, 	2511, 	2970, 	3633, 	4675, 	6548, 	10917, 	32757, 	-32757, 	-10917, 	-6548, 	-4675, 	-3633, 	-2970, 	-2511, 	-2173, 	-1915, 	-1711, 	-1545, 	-1408, 	-1293, 	-1195, 	-1110, 	-1035, 	-970, 	-912, 	-860, 	-813, 	-771, 	-732, 	-697, 	-665, 	-635, 	-607, 	-582, 	-558, 	-536, 	-515, 	-495, 	-477, 	-459, 	-443, 	-427, 	-413, 	-398, 	-385, 	-372, 	-360, 	-348, 	-337, 	-326, 	-316, 	-306, 	-297, 	-287, 	-279, 	-270, 	-262, 	-254, 	-246, 	-238, 	-231, 	-224, 	-217, 	-210, 	-203, 	-197, 	-190, 	-184, 	-178, 	-172, 	-167, 	-161, 	-155, 	-150, 	-145, 	-139, 	-134, 	-129, 	-124, 	-119, 	-114, 	-110, 	-105, 	-100, 	-96, 	-91, 	-87, 	-82, 	-78, 	-73, 	-69, 	-65, 	-61, 	-56, 	-52, 	-48, 	-44, 	-40, 	-36, 	-32, 	-28, 	-24, 	-20, 	-16, 	-12, 	-8, 	-4
};

#if 0

static SLIM_ROM slim_fixed_point SLIM_FIXED_POINT_TABLE_SIN[] = {
	0, 	4, 	8, 	11, 	15, 	19, 	23, 	27, 	31, 	35, 	39, 	43, 	47, 	51, 	55, 	59, 	63, 	67, 	71, 	74, 	78, 	82, 	86, 	90, 	93, 	97, 	101, 	104, 	108, 	112, 	115, 	119, 	122, 	126, 	129, 	133, 	136, 	139, 	143, 	146, 	149, 	153, 	156, 	159, 	162, 	165, 	168, 	171, 	174, 	177, 	180, 	183, 	185, 	188, 	191, 	193, 	196, 	199, 	201, 	204, 	206, 	208, 	211, 	213, 	215, 	217, 	219, 	221, 	223, 	225, 	227, 	229, 	231, 	232, 	234, 	235, 	237, 	238, 	240, 	241, 	242, 	244, 	245, 	246, 	247, 	248, 	249, 	250, 	251, 	251, 	252, 	253, 	253, 	254, 	254, 	255, 	255, 	255, 	255, 	255, 	255, 	255, 	255, 	255, 	255, 	255, 	255, 	254, 	254, 	253, 	253, 	252, 	251, 	251, 	250, 	249, 	248, 	247, 	246, 	245, 	244, 	242, 	241, 	240, 	238, 	237, 	235, 	234, 	232, 	231, 	229, 	227, 	225, 	223, 	221, 	219, 	217, 	215, 	213, 	211, 	208, 	206, 	204, 	201, 	199, 	196, 	193, 	191, 	188, 	185, 	183, 	180, 	177, 	174, 	171, 	168, 	165, 	162, 	159, 	156, 	153, 	149, 	146, 	143, 	139, 	136, 	133, 	129, 	126, 	122, 	119, 	115, 	112, 	108, 	104, 	101, 	97, 	93, 	90, 	86, 	82, 	78, 	74, 	71, 	67, 	63, 	59, 	55, 	51, 	47, 	43, 	39, 	35, 	31, 	27, 	23, 	19, 	15, 	11, 	8, 	4
};

static SLIM_ROM slim_fixed_point SLIM_FIXED_POINT_TABLE_COS[] = {
	256, 	255, 	255, 	255, 	255, 	255, 	254, 	254, 	254, 	253, 	252, 	252, 	251, 	250, 	249, 	248, 	248, 	247, 	245, 	244, 	243, 	242, 	241, 	239, 	238, 	236, 	235, 	233, 	231, 	230, 	228, 	226, 	224, 	222, 	220, 	218, 	216, 	214, 	212, 	209, 	207, 	205, 	202, 	200, 	197, 	195, 	192, 	189, 	187, 	184, 	181, 	178, 	176, 	173, 	170, 	167, 	164, 	160, 	157, 	154, 	151, 	148, 	144, 	141, 	138, 	134, 	131, 	128, 	124, 	121, 	117, 	113, 	110, 	106, 	103, 	99, 	95, 	91, 	88, 	84, 	80, 	76, 	72, 	69, 	65, 	61, 	57, 	53, 	49, 	45, 	41, 	37, 	33, 	29, 	25, 	21, 	17, 	13, 	10, 	6, 	2, 	-2, 	-6, 	-10, 	-13, 	-17, 	-21, 	-25, 	-29, 	-33, 	-37, 	-41, 	-45, 	-49, 	-53, 	-57, 	-61, 	-65, 	-69, 	-72, 	-76, 	-80, 	-84, 	-88, 	-91, 	-95, 	-99, 	-103, 	-106, 	-110, 	-113, 	-117, 	-121, 	-124, 	-127, 	-131, 	-134, 	-138, 	-141, 	-144, 	-148, 	-151, 	-154, 	-157, 	-160, 	-164, 	-167, 	-170, 	-173, 	-176, 	-178, 	-181, 	-184, 	-187, 	-189, 	-192, 	-195, 	-197, 	-200, 	-202, 	-205, 	-207, 	-209, 	-212, 	-214, 	-216, 	-218, 	-220, 	-222, 	-224, 	-226, 	-228, 	-230, 	-231, 	-233, 	-235, 	-236, 	-238, 	-239, 	-241, 	-242, 	-243, 	-244, 	-245, 	-247, 	-248, 	-248, 	-249, 	-250, 	-251, 	-252, 	-252, 	-253, 	-254, 	-254, 	-254, 	-255, 	-255, 	-255, 	-255, 	-255
};

static slim_fixed_point
slim_fixed_point_sin(slim_fixed_point a)
{
	return SLIM_FIXED_POINT_TABLE_SIN[(a / 4) % 201];
}

static slim_fixed_point
slim_fixed_point_cos(slim_fixed_point a)
{
	return SLIM_FIXED_POINT_TABLE_COS[(a / 4) % 201];
}
#endif

static slim_fixed_point
slim_fixed_point_tan(slim_fixed_point a)
{
	return SLIM_FIXED_POINT_TABLE_TAN[(a / 4) % 201];
}


static slim_int 
pixelMapTypeToPixelBytes(slim_int in_pixel_map_type) {
	if (in_pixel_map_type == SLIM_WWWPIXMAP_RGB32 || 
		in_pixel_map_type == SLIM_WWWPIXMAP_ARGB32 ||
		in_pixel_map_type == SLIM_WWWPIXMAP_RGB32MASK) {
		return 4;
	} else if (in_pixel_map_type == SLIM_WWWPIXMAP_RGB16 ||
			   in_pixel_map_type == SLIM_WWWPIXMAP_RGB16_RE ||
			   in_pixel_map_type == SLIM_WWWPIXMAP_ARGB16 ||
			   in_pixel_map_type == SLIM_WWWPIXMAP_ARGB16_RE ||
			   in_pixel_map_type == SLIM_WWWPIXMAP_RGB16MASK ||
			   in_pixel_map_type == SLIM_WWWPIXMAP_RGB16MASK_RE ||
			   in_pixel_map_type == SLIM_WWWPIXMAP_RGAB16) {
		return 2;
	} else {
		SLIM_ASSERT(slim_false);
		return 0;
	}
}


#ifdef SLIM_CONFIG_SMIL_USE_COPYAREA
static void
TSMILPageMaker_CopyArea(TSMILPageMaker *self, TRect *in_r, slim_int in_dx, slim_int in_dy)
{
	TAWSDrawContext dc;
	dc = TBrowserPane_AWSGetDrawContext(TSMILPageMaker_Pane(self), in_r);
	TBrowserPane_AWSCopyArea(TSMILPageMaker_Pane(self), dc, in_r, in_dx, in_dy);
	TBrowserPane_AWSReleaseDrawContext(TSMILPageMaker_Pane(self), dc);
}


static void
TSMILPageMaker_PushWipe_Area(TSMILPageMaker *self, TRect *in_rect, slim_int in_prev_percent, slim_int in_current_percent)
{
	slim_int x_prev, x_cur;
	TRect r;

	x_prev = (in_rect->fWidth * in_prev_percent) / 100;
	x_cur = (in_rect->fWidth * in_current_percent) / 100;

	r.fX = in_rect->fX + x_prev;
	r.fY = in_rect->fY;
	r.fWidth = in_rect->fWidth - x_cur;
	r.fHeight = in_rect->fHeight;

	TSMILPageMaker_CopyArea(self, &r, x_cur - x_prev, 0);
}
#endif


static void
TransitionBarWipeLeftToRight(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int x_from, x_to, y;
	slim_int current_pos;
	slim_int pixel_bytes;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	x_from = (out_pixmap->fWidth * in_prev_percent) / 100;
	x_to = (out_pixmap->fWidth * in_current_percent) / 100;

	for (y = 0; y < out_pixmap->fHeight; y++) {
		current_pos = y * rowbytes + x_from * pixel_bytes;
		slim_memcpy(out_pixel0 + current_pos, fg_pixel0 + current_pos, (x_to - x_from) * pixel_bytes);
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);

	out_update_region->fRect[0].fX = x_from;
	out_update_region->fRect[0].fY = 0;
	out_update_region->fRect[0].fWidth = x_to - x_from;
	out_update_region->fRect[0].fHeight = out_pixmap->fHeight;
	out_update_region->fNumRects = 1;
}


static void
TransitionBarWipeTopToBottom(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int y_from, y_to;
	slim_int current_pos;
	slim_int pixel_bytes;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	y_from = (out_pixmap->fHeight * in_prev_percent) / 100;
	y_to = (out_pixmap->fHeight * in_current_percent) / 100;

	current_pos = y_from * rowbytes;
	slim_memcpy(out_pixel0 + current_pos, fg_pixel0 + current_pos, (y_to - y_from) * rowbytes);

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);

	TRect_SetXYWH(&out_update_region->fRect[0], 0, y_from, out_pixmap->fWidth, y_to - y_from);
	out_update_region->fNumRects = 1;
}


static void
TransitionBoxWipeTopLeft(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int x_from, x_to, y;
	slim_int y_from, y_to;
	slim_int current_pos;
	slim_int pixel_bytes;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	x_from = (out_pixmap->fWidth * in_prev_percent) / 100;
	x_to = (out_pixmap->fWidth * in_current_percent) / 100;
	y_from = (out_pixmap->fHeight * in_prev_percent) / 100;
	y_to = (out_pixmap->fHeight * in_current_percent) / 100;

	for (y = 0; y < y_from; y++) {
		current_pos = y * rowbytes + x_from * pixel_bytes;
		slim_memcpy(out_pixel0 + current_pos, fg_pixel0 + current_pos, (x_to - x_from) * pixel_bytes);
	}
	for (y = y_from; y < y_to; y++) {
		current_pos = y * rowbytes;
		slim_memcpy(out_pixel0 + current_pos, fg_pixel0 + current_pos, x_to * pixel_bytes);
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);

	TRect_SetXYWH(&out_update_region->fRect[0], x_from, 0, x_to - x_from, y_from);
	TRect_SetXYWH(&out_update_region->fRect[1], 0, y_from, out_pixmap->fWidth, y_to - y_from);
	out_update_region->fNumRects = 2;

	TRect_SetXYWH(&out_update_region->fRect[0], 0, 0, out_pixmap->fWidth, out_pixmap->fHeight);
	out_update_region->fNumRects = 1;

}


static void
TransitionBoxWipeTopRight(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int x_from, x_to, y;
	slim_int y_from, y_to;
	slim_int current_pos;
	slim_int pixel_bytes;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	x_from = out_pixmap->fWidth - (out_pixmap->fWidth * in_prev_percent) / 100;
	x_to = out_pixmap->fWidth - (out_pixmap->fWidth * in_current_percent) / 100;
	y_from = (out_pixmap->fHeight * in_prev_percent) / 100;
	y_to = (out_pixmap->fHeight * in_current_percent) / 100;

	for (y = 0; y < y_from; y++) {
		current_pos = y * rowbytes + x_to * pixel_bytes;
		slim_memcpy(out_pixel0 + current_pos, fg_pixel0 + current_pos, (x_from - x_to) * pixel_bytes);
	}
	for (y = y_from; y < y_to; y++) {
		current_pos = y * rowbytes + x_to * pixel_bytes;
		slim_memcpy(out_pixel0 + current_pos, fg_pixel0 + current_pos, (out_pixmap->fWidth - x_to) * pixel_bytes);
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);

	TRect_SetXYWH(&out_update_region->fRect[0], x_to, 0, x_from - x_to, y_from);
	TRect_SetXYWH(&out_update_region->fRect[1], x_to, y_from, out_pixmap->fWidth - x_to, y_to - y_from);
	out_update_region->fNumRects = 2;
}


static void
TransitionBoxWipeBottomRight(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int x_from, x_to, y;
	slim_int y_from, y_to;
	slim_int current_pos;
	slim_int pixel_bytes;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	x_from = out_pixmap->fWidth - (out_pixmap->fWidth * in_prev_percent) / 100;
	x_to = out_pixmap->fWidth - (out_pixmap->fWidth * in_current_percent) / 100;
	y_from = out_pixmap->fHeight - (out_pixmap->fHeight * in_prev_percent) / 100;
	y_to = out_pixmap->fHeight - (out_pixmap->fHeight * in_current_percent) / 100;

	for (y = y_to; y < out_pixmap->fHeight; y++) {
		current_pos = y * rowbytes + x_to * pixel_bytes;
		slim_memcpy(out_pixel0 + current_pos, fg_pixel0 + current_pos, (x_from - x_to) * pixel_bytes);
	}
	for (y = y_to; y < y_from; y++) {
		current_pos = y * rowbytes + x_to * pixel_bytes;
		slim_memcpy(out_pixel0 + current_pos, fg_pixel0 + current_pos, (out_pixmap->fWidth - x_to) * pixel_bytes);
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);

	TRect_SetXYWH(&out_update_region->fRect[0], x_to, y_from, x_from - x_to, out_pixmap->fHeight - y_to);
	TRect_SetXYWH(&out_update_region->fRect[1], x_to, y_to, out_pixmap->fWidth - x_to, y_from - y_to);
	out_update_region->fNumRects = 2;
}


static void
TransitionBoxWipeBottomLeft(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int x_from, x_to, y;
	slim_int y_from, y_to;
	slim_int current_pos;
	slim_int pixel_bytes;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	x_from = (out_pixmap->fWidth * in_prev_percent) / 100;
	x_to = (out_pixmap->fWidth * in_current_percent) / 100;
	y_from = out_pixmap->fHeight - (out_pixmap->fHeight * in_prev_percent) / 100;
	y_to = out_pixmap->fHeight - (out_pixmap->fHeight * in_current_percent) / 100;

	for (y = y_from; y < out_pixmap->fHeight; y++) {
		current_pos = y * rowbytes + x_from * pixel_bytes;
		slim_memcpy(out_pixel0 + current_pos, fg_pixel0 + current_pos, (x_to - x_from) * pixel_bytes);
	}
	for (y = y_to; y < y_from; y++) {
		current_pos = y * rowbytes;
		slim_memcpy(out_pixel0 + current_pos, fg_pixel0 + current_pos, x_to * pixel_bytes);
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);

	TRect_SetXYWH(&out_update_region->fRect[0], x_from, y_from, x_to - x_from, out_pixmap->fHeight - y_from);
	TRect_SetXYWH(&out_update_region->fRect[1], 0, y_to, x_to, y_from - y_to);
	out_update_region->fNumRects = 2;
}



#define SMILTransition_BlendColorOne(in_fg, in_bg, in_percent) \
        (((in_fg) * (100 - (in_percent)) + (in_bg) * (in_percent)) / 100)

#ifdef SLIM_CONFIG_SMIL_COLOR_RGAB16

#define SLIM_COLOR_RGAB16_PEEK_OPAQUE(c) (((c) >> 5) & 1)
#define SLIM_COLOR_RGAB16_PEEK_RED(c) (((c) >> 11) & 0x1f)
#define SLIM_COLOR_RGAB16_PEEK_GREEN(c) (((c) >> 6) & 0x1f)
#define SLIM_COLOR_RGAB16_PEEK_BLUE(c) ((c) & 0x1f)
#define SLIM_COLOR_RGAB16_ARGB(a, r, g, b) ((slim_half)((((r) & 0x1f) << 11) | (((g) & 0x1f) << 6) | (((a) & 1) << 5) | ((b) & 0x1f)))


#define TColor_Blend_RGAB16(in_fg, in_bg, in_percent) \
        SLIM_COLOR_RGAB16_ARGB(1, \
            SMILTransition_BlendColorOne(SLIM_COLOR_RGAB16_PEEK_RED((in_fg)), \
                                         SLIM_COLOR_RGAB16_PEEK_RED((in_bg)), \
                                         (in_percent)), \
            SMILTransition_BlendColorOne(SLIM_COLOR_RGAB16_PEEK_GREEN((in_fg)), \
                                         SLIM_COLOR_RGAB16_PEEK_GREEN((in_bg)), \
                                         (in_percent)), \
            SMILTransition_BlendColorOne(SLIM_COLOR_RGAB16_PEEK_BLUE((in_fg)), \
                                         SLIM_COLOR_RGAB16_PEEK_BLUE((in_bg)), \
                                         (in_percent)))

#define TColor_ARGB32ToRGAB16(in_color) \
        SLIM_COLOR_RGAB16_ARGB(1, \
            (SLIM_COLOR_PEEK_RED((in_color)) >> 3), \
            (SLIM_COLOR_PEEK_GREEN((in_color)) >> 3), \
            (SLIM_COLOR_PEEK_BLUE((in_color)) >> 3))
#else

#define SLIM_COLOR_ARGB16_PEEK_ALPHA(c) (((c) >> 15) & 0x1)
#define SLIM_COLOR_ARGB16_PEEK_RED(c) (((c) >> 10) & 0x1f)
#define SLIM_COLOR_ARGB16_PEEK_GREEN(c) (((c) >> 5) & 0x1f)
#define SLIM_COLOR_ARGB16_PEEK_BLUE(c) ((c) & 0x1f)
#define SLIM_COLOR_ARGB16_ARGB(a, r, g, b) ((slim_half)((((a) & 0x1) << 15) | (((r) & 0x1f) << 10) | (((g) & 0x1f) << 5) | ((b) & 0x1f)))

#define TColor_Blend_ARGB16(in_fg, in_bg, in_percent) \
        SLIM_COLOR_ARGB16_ARGB(0, \
            SMILTransition_BlendColorOne(SLIM_COLOR_ARGB16_PEEK_RED((in_fg)), \
                                         SLIM_COLOR_ARGB16_PEEK_RED((in_bg)), \
                                         (in_percent)), \
            SMILTransition_BlendColorOne(SLIM_COLOR_ARGB16_PEEK_GREEN((in_fg)), \
                                         SLIM_COLOR_ARGB16_PEEK_GREEN((in_bg)), \
                                         (in_percent)), \
            SMILTransition_BlendColorOne(SLIM_COLOR_ARGB16_PEEK_BLUE((in_fg)), \
                                         SLIM_COLOR_ARGB16_PEEK_BLUE((in_bg)), \
                                         (in_percent)))

#define TColor_ARGB32ToARGB16(in_color) \
        SLIM_COLOR_ARGB16_ARGB(0, \
            (SLIM_COLOR_PEEK_RED((in_color)) >> 3), \
            (SLIM_COLOR_PEEK_GREEN((in_color)) >> 3), \
            (SLIM_COLOR_PEEK_BLUE((in_color)) >> 3))
#endif


#define TColor_Blend_ARGB32(in_fg, in_bg, in_percent) \
        SLIM_COLOR_ARGB( \
            SMILTransition_BlendColorOne(SLIM_COLOR_PEEK_ALPHA((in_fg)), \
                                         SLIM_COLOR_PEEK_ALPHA((in_bg)), \
                                         (in_percent)), \
            SMILTransition_BlendColorOne(SLIM_COLOR_PEEK_RED((in_fg)), \
                                         SLIM_COLOR_PEEK_RED((in_bg)), \
                                         (in_percent)), \
            SMILTransition_BlendColorOne(SLIM_COLOR_PEEK_GREEN((in_fg)), \
                                         SLIM_COLOR_PEEK_GREEN((in_bg)), \
                                         (in_percent)), \
            SMILTransition_BlendColorOne(SLIM_COLOR_PEEK_BLUE((in_fg)), \
                                         SLIM_COLOR_PEEK_BLUE((in_bg)), \
                                         (in_percent)))


static void
TransitionFade_FadeFromColor_c32(TColor in_color, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_word *fg_pixel0, *bg_pixel0, *out_pixel0;
	slim_word *out, *fg, *bg;
	slim_int x, y;
	slim_int current_pos;
	slim_int current_row;

	SLIM_ASSERT(out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB32 ||
				out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB32);
	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	bg_pixel0 = TWWWPixelMap_LockPixel(in_bg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	for (y = 0; y < out_pixmap->fHeight; y++) {
		current_row = y * out_pixmap->fWidth;
		for (x = 0; x < out_pixmap->fWidth; x++) {
			current_pos = current_row + x;
			out = (slim_word *)(out_pixel0 + current_pos);
			fg = (slim_word *)(fg_pixel0 + current_pos);
			bg = (slim_word *)(bg_pixel0 + current_pos);
			if (0xff == SLIM_COLOR_PEEK_TRANSPARENT(*fg)) {
				*out = *bg;
			} else {
				*out = TColor_Blend_ARGB32(in_color, *fg, in_current_percent);
			}
		}
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_bg_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);
}


static void
TransitionFade_FadeFromColor_c16(TColor in_color, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *bg_pixel0, *out_pixel0;
	slim_half *out, *fg, *bg;
	slim_int rowbytes;
	slim_int pixel_bytes;
	slim_int x, y;
	slim_int current_pos;
	slim_int current_row;

	SLIM_ASSERT(out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB16 ||
		    out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGAB16);
	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}
	pixel_bytes = 2;
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	bg_pixel0 = TWWWPixelMap_LockPixel(in_bg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	for (y = 0; y < out_pixmap->fHeight; y++) {
		current_row = y * rowbytes;
		for (x = 0; x < out_pixmap->fWidth; x++) {
			current_pos = current_row + x * pixel_bytes;
			out = (slim_half *)(out_pixel0 + current_pos);
			fg = (slim_half *)(fg_pixel0 + current_pos);
			bg = (slim_half*)(bg_pixel0 + current_pos);

#ifdef SLIM_CONFIG_SMIL_COLOR_RGAB16
			SLIM_ASSERT(out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGAB16);
			if (SLIM_COLOR_RGAB16_PEEK_OPAQUE(*fg) == 0) {
				*out = *bg;
			} else {
				*out = (slim_half)TColor_Blend_RGAB16(TColor_ARGB32ToRGAB16(in_color), *fg, in_current_percent);
			}
#else
			SLIM_ASSERT(out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB16);
			if (SLIM_COLOR_ARGB16_PEEK_ALPHA(*fg) != 0) {
				*out = *bg;
			} else {
				*out = (slim_half)TColor_Blend_ARGB16(TColor_ARGB32ToARGB16(in_color), *fg, in_current_percent);
			}
#endif
		}
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_bg_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);
}


static void
TransitionFade_FadeFromColor(TColor in_color, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TRect_SetXYWH(&out_update_region->fRect[0], 0, 0, out_pixmap->fWidth, out_pixmap->fHeight);
	out_update_region->fNumRects = 1;

	if (out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB32 ||
		out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB32) {
		TransitionFade_FadeFromColor_c32(in_color, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
		return;
	}
	if (out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB16 ||
		out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGAB16) {
		TransitionFade_FadeFromColor_c16(in_color, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
		return;
	}

	SLIM_ASSERT_MSG(slim_false, "unsupported color type");
	return;
}


static void
TransitionFade_FadeToColor_c32(TColor in_color, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_word *fg_pixel0, *bg_pixel0, *out_pixel0;
	slim_word *out, *fg, *bg;
	slim_int x, y;
	slim_int current_pos;
	slim_int current_row;

	SLIM_ASSERT(out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB32 ||
		    out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB32);
	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	bg_pixel0 = TWWWPixelMap_LockPixel(in_bg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	for (y = 0; y < out_pixmap->fHeight; y++) {
		current_row = y * out_pixmap->fWidth;
		for (x = 0; x < out_pixmap->fWidth; x++) {
			current_pos = current_row + x;
			out = (slim_word *)(out_pixel0 + current_pos);
			fg = (slim_word *)(fg_pixel0 + current_pos);
			bg = (slim_word *)(bg_pixel0 + current_pos);
			if (0xff == SLIM_COLOR_PEEK_TRANSPARENT(*fg)) {
				*out = *bg;
			} else {
				*out = TColor_Blend_ARGB32(*fg, in_color, in_current_percent);
			}
		}
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_bg_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);
}


static void
TransitionFade_FadeToColor_c16(TColor in_color, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *bg_pixel0, *out_pixel0;
	slim_half *out, *fg, *bg;
	slim_int rowbytes;
	slim_int pixel_bytes;
	slim_int x, y;
	slim_int current_pos;
	slim_int current_row;

	SLIM_ASSERT(out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB16 ||
		    out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGAB16);
	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = 2;
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	bg_pixel0 = TWWWPixelMap_LockPixel(in_bg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	for (y = 0; y < out_pixmap->fHeight; y++) {
		current_row = y * rowbytes;
		for (x = 0; x < out_pixmap->fWidth; x++) {
			current_pos = current_row + x * pixel_bytes;
			out = (slim_half *)(out_pixel0 + current_pos);
			fg = (slim_half *)(fg_pixel0 + current_pos);
			bg = (slim_half*)(bg_pixel0 + current_pos);
#ifdef SLIM_CONFIG_SMIL_COLOR_RGAB16
			SLIM_ASSERT(out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGAB16);
			if (SLIM_COLOR_RGAB16_PEEK_OPAQUE(*fg) != 1) {
				*out = *bg;
			} else {
				*out = (slim_half)TColor_Blend_RGAB16(*fg, TColor_ARGB32ToRGAB16(in_color), in_current_percent);
			}
#else
			SLIM_ASSERT(out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB16);
			if(SLIM_COLOR_ARGB16_PEEK_ALPHA(*fg) != 0){
				*out = *bg;
			} else {
				*out = (slim_half)TColor_Blend_ARGB16(*fg, TColor_ARGB32ToARGB16(in_color), in_current_percent);
			}
#endif
		}
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_bg_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);
}


static void
TransitionFade_FadeToColor(TColor in_color, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TRect_SetXYWH(&out_update_region->fRect[0], 0, 0, out_pixmap->fWidth, out_pixmap->fHeight);
	out_update_region->fNumRects = 1;

	if (out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB32 ||
		out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB32) {
		TransitionFade_FadeToColor_c32(in_color, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
		return;
	}
	if (out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB16 ||
		out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGAB16) {
		TransitionFade_FadeToColor_c16(in_color, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
		return;
	}

	SLIM_ASSERT_MSG(slim_false, "unsupported color type");
	return;
}


#ifdef SLIM_CONFIG_SMIL_DISSOLVE
static void Transition_DissolvePattern(slim_int *out_pattern, slim_int in_percent);
static void
TransitionFade_CrossDissolve_c16(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *out_pixel0;
	slim_half *out, *fg;
	slim_int rowbytes;
	slim_int pixel_bytes;
	slim_int x, y, i;
	slim_int current_pos;
	slim_int current_row;
	slim_int pattern[13];

	SLIM_ASSERT(out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB16 ||
				out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGAB16);
	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = 2;
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	Transition_DissolvePattern(pattern, in_current_percent);
	i = 0;
	for (y = 0; y < out_pixmap->fHeight; y++) {
		current_row = y * rowbytes;
		for (x = 0; x < out_pixmap->fWidth; x++) {
			i++;
			current_pos = current_row + x * pixel_bytes;
			out = (slim_half *)(out_pixel0 + current_pos);
			fg = (slim_half *)(fg_pixel0 + current_pos);
			if (pattern[i % 13]) {
				*out = *fg;
			} else {
				/* do nothing */
			}
		}
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);
}

static void
TransitionFade_CrossDissolve_c32(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_word *fg_pixel0, *out_pixel0;
	slim_word *out, *fg;
	slim_int x, y, i;
	slim_int current_pos;
	slim_int current_row;
	slim_int pattern[13];

	SLIM_ASSERT(out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB32 ||
				out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB32);
	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	Transition_DissolvePattern(pattern, in_current_percent);
	i = 0;
	for (y = 0; y < out_pixmap->fHeight; y++) {
		current_row = y * out_pixmap->fWidth;
		for (x = 0; x < out_pixmap->fWidth; x++) {
			i++;
			current_pos = current_row + x;
			out = (slim_word *)(out_pixel0 + current_pos);
			fg = (slim_word *)(fg_pixel0 + current_pos);
			if (pattern[i % 13]) {
				*out = *fg;
			} else {
				/* do nothing */
			}
		}
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);
}

#else

static void
TransitionFade_CrossfadeX(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *bg_pixel0, *out_pixel0;
	slim_half *out, *fg, *bg;
	slim_int rowbytes;
	slim_int pixel_bytes;
	slim_int x, y;
	slim_int current_pos;
	slim_int current_row;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	bg_pixel0 = TWWWPixelMap_LockPixel(in_bg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	for (y = 0; y < out_pixmap->fHeight; y++) {
		current_row = y * rowbytes;
		for (x = 0; x < out_pixmap->fWidth; x++) {
			current_pos = current_row + x * pixel_bytes;
			out = (slim_half *)(out_pixel0 + current_pos);
			fg = (slim_half *)(fg_pixel0 + current_pos);
			bg = (slim_half *)(bg_pixel0 + current_pos);
#ifdef SLIM_CONFIG_SMIL_COLOR_RGAB16
			if (SLIM_COLOR_RGAB16_PEEK_OPAQUE(*fg) != 1) {
				*out = *bg;
			} else {
				*out = (slim_half)TColor_Blend_RGAB16(*bg, *fg, in_current_percent);
			}
#else
			if (SLIM_COLOR_ARGB16_PEEK_ALPHA(*fg) != 0) {
				*out = *bg;
			} else {
				*out = (slim_half)TColor_Blend_ARGB16(*bg, *fg, in_current_percent);
			}
#endif
		}
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_bg_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);
}
#endif

static void
TransitionFade_Crossfade(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TRect_SetXYWH(&out_update_region->fRect[0], 0, 0, out_pixmap->fWidth, out_pixmap->fHeight);
	out_update_region->fNumRects = 1;

#ifdef SLIM_CONFIG_SMIL_DISSOLVE
	if (out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB32 ||
		out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB32) {
		TransitionFade_CrossDissolve_c32(in_dummy, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
		return;
	}
	if (out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB16 ||
		out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGAB16) {
		TransitionFade_CrossDissolve_c16(in_dummy, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
		return;
	}

	SLIM_ASSERT_MSG(slim_false, "unsupported color type");
	return;
#else
	TransitionFade_CrossfadeX(in_dummy, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent);
#endif
}


/* ugh! */
#define M_PI_FP SLIM_FIXED_POINT(31415, 10000)
#define EPS_FP SLIM_FIXED_POINT(1, 100)

static slim_int
ClockWipe_ClockWiseTwelve_WiperX(slim_fixed_point in_theta, slim_int in_y, slim_int in_width, slim_int in_height)
{
	slim_int x;
	slim_fixed_point tan_res;

	if (SLIM_ABS((in_theta - M_PI_FP / 2)) < EPS_FP) {
		return in_width;
	} else if (SLIM_ABS((in_theta - 3 * M_PI_FP / 2)) < EPS_FP) {
		return 0;
	} else {
		tan_res = slim_fixed_point_tan(in_theta);
	}
  
	x = SLIM_FIXED_POINT_INT(SLIM_FIXED_POINT_IMUL((in_height / 2 - in_y), tan_res)) + in_width / 2;

	if (((in_theta >= 0) && (in_theta < M_PI_FP / 2)) || 
		((in_theta >= M_PI_FP / 2) && (in_theta < M_PI_FP))) {
		x = SLIM_MIN(x, in_width);
	} else if (((in_theta >= M_PI_FP) && (in_theta < 3 * M_PI_FP / 2)) ||
			   ((in_theta >= 3 * M_PI_FP / 2) && (in_theta <= 2 * M_PI_FP))) {
		x = SLIM_MAX(x, 0);
	} else {
		SLIM_ASSERT(slim_false);
	}
  
	return x;
}

static slim_int
ClockWipe_ClockWiseTwelve_Phase(slim_fixed_point in_theta)
{
	if ((in_theta >= 0) && (in_theta < M_PI_FP / 2)) {
		return 1;
	} else if ((in_theta >= M_PI_FP / 2) && (in_theta < M_PI_FP)) {
		return 2;
	} else if ((in_theta >= M_PI_FP) && (in_theta < 3 * M_PI_FP / 2)) {
		return 3;
	} else if ((in_theta >= 3 * M_PI_FP / 2) && (in_theta <= 2 * M_PI_FP)) {
		return 4;
	} else {
		SLIM_ASSERT(slim_false);
		return 1;
	}
}

static void
TransitionClockWipe_ClockWiseTwelve_Phase1(slim_fixed_point in_theta_to, TWWWPixelMap *in_out_pixmap, slim_byte *in_fg_pixel0, slim_byte *in_out_pixel0, slim_int in_rowbytes, slim_int in_pixel_bytes)
{
	slim_int x_to;
	slim_int y;
	slim_int current_pos;

	for (y = 0; y < in_out_pixmap->fHeight / 2; y++) {
		current_pos = y * in_rowbytes + (in_out_pixmap->fWidth / 2) * in_pixel_bytes ;
		x_to = ClockWipe_ClockWiseTwelve_WiperX(in_theta_to, y, in_out_pixmap->fWidth, in_out_pixmap->fHeight);
		slim_memcpy(in_out_pixel0 + current_pos, in_fg_pixel0 + current_pos, (x_to - in_out_pixmap->fWidth / 2) * in_pixel_bytes);
	}

}


static void
TransitionClockWipe_ClockWiseTwelve_Phase2(slim_fixed_point in_theta_to, TWWWPixelMap *in_out_pixmap, slim_byte *in_fg_pixel0, slim_byte *in_out_pixel0, slim_int in_rowbytes, slim_int in_pixel_bytes)
{
	slim_int x_from;
	slim_int y;
	slim_int current_pos;

	for (y = 0; y < in_out_pixmap->fHeight / 2; y++) {
		current_pos = y * in_rowbytes + (in_out_pixmap->fWidth / 2) * in_pixel_bytes ;
		slim_memcpy(in_out_pixel0 + current_pos, in_fg_pixel0 + current_pos, in_out_pixmap->fWidth * in_pixel_bytes / 2);
	}

	for (y = in_out_pixmap->fHeight / 2; y < in_out_pixmap->fHeight; y++) {
		x_from = ClockWipe_ClockWiseTwelve_WiperX(in_theta_to, y, in_out_pixmap->fWidth, in_out_pixmap->fHeight);
		current_pos = y * in_rowbytes + x_from * in_pixel_bytes;
		slim_memcpy(in_out_pixel0 + current_pos, in_fg_pixel0 + current_pos, (in_out_pixmap->fWidth - x_from) * in_pixel_bytes);
	}
}

static void
TransitionClockWipe_ClockWiseTwelve_Phase3(slim_fixed_point in_theta_to, TWWWPixelMap *in_out_pixmap, slim_byte *in_fg_pixel0, slim_byte *in_out_pixel0, slim_int in_rowbytes, slim_int in_pixel_bytes)
{
	slim_int x_from;
	slim_int y;
	slim_int current_pos;

	for (y = in_out_pixmap->fHeight / 2; y < in_out_pixmap->fHeight; y++) {
		x_from = ClockWipe_ClockWiseTwelve_WiperX(in_theta_to, y, in_out_pixmap->fWidth, in_out_pixmap->fHeight);
		current_pos = y * in_rowbytes + x_from * in_pixel_bytes;
		slim_memcpy(in_out_pixel0 + current_pos, in_fg_pixel0 + current_pos, (in_out_pixmap->fWidth - x_from) * in_pixel_bytes);
	}
}


static void
TransitionClockWipe_ClockWiseTwelve_Phase4(slim_fixed_point in_theta_to, TWWWPixelMap *in_out_pixmap, slim_byte *in_fg_pixel0, slim_byte *in_out_pixel0, slim_int in_rowbytes, slim_int in_pixel_bytes)
{
	slim_int x_to;
	slim_int y;
	slim_int current_pos;

	for (y = 0; y < in_out_pixmap->fHeight / 2; y++) {
		current_pos = y * in_rowbytes;
		x_to = ClockWipe_ClockWiseTwelve_WiperX(in_theta_to, y, in_out_pixmap->fWidth, in_out_pixmap->fHeight);
		slim_memcpy(in_out_pixel0 + current_pos, in_fg_pixel0 + current_pos, x_to * in_pixel_bytes);
	}

	for (y = in_out_pixmap->fHeight / 2; y < in_out_pixmap->fHeight; y++) {
		current_pos = y * in_rowbytes;
		slim_memcpy(in_out_pixel0 + current_pos, in_fg_pixel0 + current_pos, in_out_pixmap->fWidth * in_pixel_bytes / 2);
	}
}


static void
TransitionClockWipe_ClockWiseTwelve(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int pixel_bytes;
	slim_fixed_point theta_to;
	slim_int phase_to;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	theta_to = SLIM_FIXED_POINT_IMUL((in_current_percent * 2), M_PI_FP) / 100;

	phase_to = ClockWipe_ClockWiseTwelve_Phase(theta_to);

	switch (phase_to) {
	case 1:
		TransitionClockWipe_ClockWiseTwelve_Phase1(theta_to, out_pixmap, fg_pixel0, out_pixel0, rowbytes, pixel_bytes);
		out_update_region->fRect[0].fX = out_pixmap->fWidth / 2;
		out_update_region->fRect[0].fY = 0;
		out_update_region->fRect[0].fWidth = out_pixmap->fWidth - out_update_region->fRect[0].fX;
		out_update_region->fRect[0].fHeight = out_pixmap->fHeight / 2;
		out_update_region->fNumRects = 1;
		break;
	case 2:
		TransitionClockWipe_ClockWiseTwelve_Phase2(theta_to, out_pixmap, fg_pixel0, out_pixel0, rowbytes, pixel_bytes);
		out_update_region->fRect[0].fX = out_pixmap->fWidth / 2;
		out_update_region->fRect[0].fY = 0;
		out_update_region->fRect[0].fWidth = out_pixmap->fWidth - out_update_region->fRect[0].fX;
		out_update_region->fRect[0].fHeight = out_pixmap->fHeight;
		out_update_region->fNumRects = 1;
		break;
	case 3:
		TransitionClockWipe_ClockWiseTwelve_Phase3(theta_to, out_pixmap, fg_pixel0, out_pixel0, rowbytes, pixel_bytes);
		out_update_region->fRect[0].fX = 0;
		out_update_region->fRect[0].fY = out_pixmap->fHeight / 2;
		out_update_region->fRect[0].fWidth = out_pixmap->fWidth;
		out_update_region->fRect[0].fHeight = out_pixmap->fHeight - out_update_region->fRect[0].fY;
		out_update_region->fNumRects = 1;
		break;
	case 4:
		TransitionClockWipe_ClockWiseTwelve_Phase4(theta_to, out_pixmap, fg_pixel0, out_pixel0, rowbytes, pixel_bytes);
		out_update_region->fRect[0].fX = 0;
		out_update_region->fRect[0].fY = 0;
		out_update_region->fRect[0].fWidth = out_pixmap->fWidth - out_pixmap->fWidth / 2;
		out_update_region->fRect[0].fHeight = out_pixmap->fHeight;
		out_update_region->fNumRects = 1;
		break;
	default:
		SLIM_ASSERT(slim_false);
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);
}


static void
TransitionIrisWipe_Rectangle(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int x_from, y_from;
	slim_int y;
	slim_int current_pos;
	slim_int pixel_bytes;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	x_from = (out_pixmap->fWidth / 2 * (100 - in_current_percent)) / 100;
	y_from = (out_pixmap->fHeight / 2 * (100 - in_current_percent)) / 100;

	for (y = y_from; y < (out_pixmap->fHeight - y_from); y++) {
		current_pos = y * rowbytes + x_from * pixel_bytes;
		slim_memcpy(out_pixel0 + current_pos, fg_pixel0 + current_pos, ((out_pixmap->fWidth / 2 - x_from) * 2) * pixel_bytes);
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);

	out_update_region->fRect[0].fX = x_from;
	out_update_region->fRect[0].fY = y_from;
	out_update_region->fRect[0].fWidth = out_pixmap->fWidth - (x_from << 1);
	out_update_region->fRect[0].fHeight = out_pixmap->fHeight - (y_from << 1);
	out_update_region->fNumRects = 1;
}


static void
TransitionEllipseWipe_Circle(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int x, y, F;
	slim_int r, r_max;
	slim_int pos;
	slim_int pixel_bytes;
	slim_int x0, y0;
	slim_int x1, y1, x2, y2, x3, y3, x4, y4;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	/* ugh! */
	r_max = SLIM_MAX(out_pixmap->fWidth / 2, out_pixmap->fHeight / 2) + SLIM_MIN(out_pixmap->fWidth / 2, out_pixmap->fHeight / 2) / 2;
	r = (r_max * in_current_percent) / 100;
	x0 = out_pixmap->fWidth / 2;
	y0 = out_pixmap->fHeight / 2;

	x = r;
	y = 0;
	F = -2 * r + 3;
	while (x >= y) {
		x1 = x0 - x;
		x2 = x0 + x;
		y1 = y0 - y;
		y2 = y0 + y;

		x1 = SLIM_MAX(0, x1);
		x2 = SLIM_MIN(out_pixmap->fWidth, x2);
		if (y1 >= 0) {
			pos = y1 * rowbytes + x1 * pixel_bytes;
			slim_memcpy(out_pixel0 + pos, fg_pixel0 + pos, (x2 - x1) * pixel_bytes);
		}
		if (y2 < out_pixmap->fHeight) {
			pos = y2 * rowbytes + x1 * pixel_bytes;
			slim_memcpy(out_pixel0 + pos, fg_pixel0 + pos, (x2 - x1) * pixel_bytes);
		}

		x3 = x0 - y;
		x4 = x0 + y;
		y3 = y0 - x;
		y4 = y0 + x;
		x3 = SLIM_MAX(0, x3);
		x4 = SLIM_MIN(out_pixmap->fWidth, x4);
		if (y3 >= 0) {
			pos = y3 * rowbytes + x3 * pixel_bytes;
			slim_memcpy(out_pixel0 + pos, fg_pixel0 + pos, (x4 - x3) * pixel_bytes);
		}
		if (y4 < out_pixmap->fHeight) {
			pos = y4 * rowbytes + x3 * pixel_bytes;
			slim_memcpy(out_pixel0 + pos, fg_pixel0 + pos, (x4 - x3) * pixel_bytes);
		}

		if (F >= 0) {
			x--;
			F -= 4 * x;
		}
		y++;
		F += 4 * y + 2;
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);

	TRect_SetXYWH(&out_update_region->fRect[0], 0, 0, out_pixmap->fWidth, out_pixmap->fHeight);
	out_update_region->fNumRects = 1;
}


static void
TransitionSlideWipe_FromLeft(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int x_from, y;
	slim_int current_pos;
	slim_int pixel_bytes;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	x_from = out_pixmap->fWidth - (out_pixmap->fWidth * in_current_percent) / 100;

	for (y = 0; y < out_pixmap->fHeight; y++) {
		current_pos = y * rowbytes + x_from * pixel_bytes;
		slim_memcpy(out_pixel0 + y * rowbytes, fg_pixel0 + current_pos, (out_pixmap->fWidth - x_from) * pixel_bytes);
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);

	out_update_region->fRect[0].fX = 0;
	out_update_region->fRect[0].fY = 0;
	out_update_region->fRect[0].fWidth = out_pixmap->fWidth - x_from;
	out_update_region->fRect[0].fHeight = out_pixmap->fHeight;
	out_update_region->fNumRects = 1;
}


static void
TransitionSlideWipe_FromRight(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int x_from, y;
	slim_int current_pos;
	slim_int pixel_bytes;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	x_from = out_pixmap->fWidth - (out_pixmap->fWidth * in_current_percent) / 100;

	for (y = 0; y < out_pixmap->fHeight; y++) {
		current_pos = y * rowbytes + x_from * pixel_bytes;
		slim_memcpy(out_pixel0 + current_pos, fg_pixel0 + y * rowbytes, (out_pixmap->fWidth - x_from) * pixel_bytes);
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);

	out_update_region->fRect[0].fX = x_from;
	out_update_region->fRect[0].fY = 0;
	out_update_region->fRect[0].fWidth = out_pixmap->fWidth - x_from;
	out_update_region->fRect[0].fHeight = out_pixmap->fHeight;
	out_update_region->fNumRects = 1;
}


static void
TransitionSlideWipe_FromTop(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int y_wiper;
	slim_int pixel_bytes;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	y_wiper = (out_pixmap->fHeight * in_current_percent) / 100;

	slim_memcpy(out_pixel0, fg_pixel0 + (out_pixmap->fHeight - y_wiper) * rowbytes, y_wiper * rowbytes);

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);

	out_update_region->fRect[0].fX = 0;
	out_update_region->fRect[0].fY = 0;
	out_update_region->fRect[0].fWidth = out_pixmap->fWidth;
	out_update_region->fRect[0].fHeight = y_wiper;
	out_update_region->fNumRects = 1;
}


static void
TransitionSlideWipe_FromBottom(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int y_wiper;
	slim_int pixel_bytes;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	y_wiper = out_pixmap->fHeight - (out_pixmap->fHeight * in_current_percent) / 100;

	slim_memcpy(out_pixel0 + y_wiper * rowbytes, fg_pixel0, (out_pixmap->fHeight - y_wiper) * rowbytes);

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);

	out_update_region->fRect[0].fX = 0;
	out_update_region->fRect[0].fY = y_wiper;
	out_update_region->fRect[0].fWidth = out_pixmap->fWidth;
	out_update_region->fRect[0].fHeight = out_pixmap->fHeight - y_wiper;
	out_update_region->fNumRects = 1;
}


static void
TransOutSlideWipe_FromLeft(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *bg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int x_from, y;
	slim_int current_pos;
	slim_int current_row;
	slim_int pixel_bytes;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	bg_pixel0 = TWWWPixelMap_LockPixel(in_bg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	x_from = (out_pixmap->fWidth * in_current_percent) / 100;

	for (y = 0; y < out_pixmap->fHeight; y++) {
		current_pos = y * rowbytes + x_from * pixel_bytes;
		current_row = y * rowbytes;
		slim_memcpy(out_pixel0 + current_pos, fg_pixel0 + current_row, (out_pixmap->fWidth - x_from) * pixel_bytes);
		slim_memcpy(out_pixel0 + current_row, bg_pixel0 + current_row + (out_pixmap->fWidth - x_from) * pixel_bytes, x_from * pixel_bytes);
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_bg_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);

	out_update_region->fRect[0].fX = (out_pixmap->fWidth * in_prev_percent) / 100;
	out_update_region->fRect[0].fY = 0;
	out_update_region->fRect[0].fWidth = out_pixmap->fWidth - out_update_region->fRect[0].fX;
	out_update_region->fRect[0].fHeight = out_pixmap->fHeight;
	out_update_region->fNumRects = 1;
}


static void
TransOutSlideWipe_FromRight(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *bg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int x_wiper, y;
	slim_int current_pos;
	slim_int current_row;
	slim_int pixel_bytes;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	bg_pixel0 = TWWWPixelMap_LockPixel(in_bg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	x_wiper = out_pixmap->fWidth - (out_pixmap->fWidth * in_current_percent) / 100;

	for (y = 0; y < out_pixmap->fHeight; y++) {
		current_pos = y * rowbytes + x_wiper * pixel_bytes;
		current_row = y * rowbytes;
		slim_memcpy(out_pixel0 + current_row, fg_pixel0 + y * rowbytes + (out_pixmap->fWidth - x_wiper) * pixel_bytes, x_wiper * pixel_bytes);
		slim_memcpy(out_pixel0 + current_pos, bg_pixel0 + current_pos, (out_pixmap->fWidth - x_wiper) * pixel_bytes);
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_bg_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);

	out_update_region->fRect[0].fX = 0;
	out_update_region->fRect[0].fY = 0;
	out_update_region->fRect[0].fWidth = out_pixmap->fWidth - (out_pixmap->fWidth * in_prev_percent) / 100;
	out_update_region->fRect[0].fHeight = out_pixmap->fHeight;
	out_update_region->fNumRects = 1;
}


static void
TransOutSlideWipe_FromTop(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *bg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int y_wiper;
	slim_int pixel_bytes;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	bg_pixel0 = TWWWPixelMap_LockPixel(in_bg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	y_wiper = (out_pixmap->fHeight * in_current_percent) / 100;

	slim_memcpy(out_pixel0 + y_wiper * rowbytes, fg_pixel0, (out_pixmap->fHeight - y_wiper) * rowbytes);
	slim_memcpy(out_pixel0, bg_pixel0 + (out_pixmap->fHeight - y_wiper) * rowbytes, y_wiper * rowbytes);

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_bg_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);

	out_update_region->fRect[0].fX = 0;
	out_update_region->fRect[0].fY = (out_pixmap->fHeight * in_prev_percent) / 100;
	out_update_region->fRect[0].fWidth = out_pixmap->fWidth;
	out_update_region->fRect[0].fHeight = out_pixmap->fHeight - out_update_region->fRect[0].fY;
	out_update_region->fNumRects = 1;
}


static void
TransOutSlideWipe_FromBottom(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *bg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int y_wiper;
	slim_int pixel_bytes;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	bg_pixel0 = TWWWPixelMap_LockPixel(in_bg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	y_wiper = out_pixmap->fHeight - (out_pixmap->fHeight * in_current_percent) / 100;

	slim_memcpy(out_pixel0, fg_pixel0 + (out_pixmap->fHeight - y_wiper) * rowbytes, y_wiper * rowbytes);
	slim_memcpy(out_pixel0 + y_wiper * rowbytes, bg_pixel0, (out_pixmap->fHeight - y_wiper) * rowbytes);

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_bg_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);

	out_update_region->fRect[0].fX = 0;
	out_update_region->fRect[0].fY = 0;
	out_update_region->fRect[0].fWidth = out_pixmap->fWidth;
	out_update_region->fRect[0].fHeight = out_pixmap->fHeight - (out_pixmap->fHeight * in_prev_percent) / 100;
	out_update_region->fNumRects = 1;
}


#define TSMILPageMaker_SnakeWipe_WiperSize(in_width, in_height) 8

static void
TransitionSnakeWipe_TopLeftHorizontal(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int y;
	slim_int y_to;
	slim_int rect_height, mod_width;
	slim_int base;
	slim_int pixel_bytes;
	slim_int max_wipe, current_wipe;
	slim_int max_wipe_x, max_wipe_y;
	slim_int line_wipe;
	slim_int size;
	slim_int y_mod_from, y_mod_to;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	size = TSMILPageMaker_SnakeWipe_WiperSize(out_pixmap->fWidth, out_pixmap->fHeight);
	max_wipe_x = (out_pixmap->fWidth / size) + ((out_pixmap->fWidth % size) > 0 ? 1 : 0);
	max_wipe_y = (out_pixmap->fHeight / size) + ((out_pixmap->fHeight % size) > 0 ? 1 : 0);
	max_wipe = max_wipe_x * max_wipe_y;
	current_wipe = (max_wipe * in_current_percent) / 100;

	line_wipe = out_pixmap->fWidth / size;
	if (line_wipe > 0) {
		rect_height = current_wipe / line_wipe * size;
		mod_width = (current_wipe % line_wipe) * size;
	} else {
		rect_height = current_wipe * size;
		mod_width = out_pixmap->fWidth;
	}

	y_to = SLIM_MIN(rect_height, out_pixmap->fHeight);
	for (y = 0; y < y_to; y++) {
		base = y * rowbytes;
		slim_memcpy(out_pixel0 + base, fg_pixel0 + base, out_pixmap->fWidth * pixel_bytes);
	}

	y_mod_from = y_to;
	y_mod_to = SLIM_MIN(rect_height + size, out_pixmap->fHeight);
	for (y = y_mod_from; y < y_mod_to; y++) {
		if ((y / size) % 2 != 0) {
			base = y * rowbytes + (out_pixmap->fWidth - mod_width) * pixel_bytes;
			slim_memcpy(out_pixel0 + base, fg_pixel0 + base, mod_width * pixel_bytes);
		} else {
			base = y * rowbytes;
		  	slim_memcpy(out_pixel0 + base, fg_pixel0 + base, mod_width * pixel_bytes);
		}
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);

	out_update_region->fRect[0].fX = 0;
	out_update_region->fRect[0].fY = current_wipe / max_wipe_x - size;
	out_update_region->fRect[0].fWidth = out_pixmap->fWidth;
	out_update_region->fRect[0].fHeight = out_pixmap->fHeight - out_update_region->fRect[0].fY + size;
	out_update_region->fNumRects = 1;
}


static void
TransitionSnakeWipe_TopLeftVertical(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *fg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int y;
	slim_int rect_width, mod_height;
	slim_int base;
	slim_int pixel_bytes;
	slim_int max_wipe, current_wipe;
	slim_int max_wipe_x, max_wipe_y;
	slim_int line_wipe;
	slim_int size;
	slim_int y_mod_from, y_mod_to;
	slim_int mod_width;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	size = TSMILPageMaker_SnakeWipe_WiperSize(out_pixmap->fWidth, out_pixmap->fHeight);
	max_wipe_x = (out_pixmap->fWidth / size) + ((out_pixmap->fWidth % size) > 0 ? 1 : 0);
	max_wipe_y = (out_pixmap->fHeight / size) + ((out_pixmap->fHeight % size) > 0 ? 1 : 0);
	max_wipe = max_wipe_x * max_wipe_y;
	current_wipe = (max_wipe * in_current_percent) / 100;

	line_wipe = out_pixmap->fHeight / size;
	if (line_wipe > 0) {
		rect_width = SLIM_MIN(out_pixmap->fWidth, (current_wipe / line_wipe) * size);
		mod_height = SLIM_MIN(out_pixmap->fHeight, (current_wipe % line_wipe) * size);
	} else {
		rect_width = SLIM_MIN(out_pixmap->fWidth, current_wipe * size);
		mod_height = out_pixmap->fHeight;
	}

	if (rect_width > 0) {
		for (y = 0; y < out_pixmap->fHeight; y++) {
			base = y * rowbytes;
			slim_memcpy(out_pixel0 + base, fg_pixel0 + base, rect_width * pixel_bytes);
		}
	}

	if ((rect_width / size) % 2 != 0) {
		y_mod_from = out_pixmap->fHeight - mod_height;
		y_mod_to = out_pixmap->fHeight;
	} else {
		y_mod_from = 0;
		y_mod_to = mod_height;
	}

	mod_width = SLIM_MIN(out_pixmap->fWidth - rect_width, size);
	if (mod_width > 0) {
		for (y = y_mod_from; y < y_mod_to; y++) {
			base = y * rowbytes + rect_width * pixel_bytes;
			slim_memcpy(out_pixel0 + base, fg_pixel0 + base, mod_width * pixel_bytes);
		}
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);

	out_update_region->fRect[0].fX = current_wipe / max_wipe_y - size;
	out_update_region->fRect[0].fY = 0;
	out_update_region->fRect[0].fWidth = out_pixmap->fWidth - out_update_region->fRect[0].fX;
	out_update_region->fRect[0].fHeight = out_pixmap->fHeight;
	out_update_region->fNumRects = 1;
}


static void
TransitionPushWipe_FromLeft(TColor in_dummy, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
#ifdef SLIM_CONFIG_SMIL_USE_COPYAREA
	TransitionSlideWipe_FromLeft(in_dummy, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
#else
	slim_byte *fg_pixel0, *bg_pixel0, *out_pixel0;
	slim_int rowbytes;
	slim_int x_from, y;
	slim_int current_pos;
	slim_int pixel_bytes;
	slim_int fg_width, bg_width;

	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = pixelMapTypeToPixelBytes(out_pixmap->fPixelMapType);
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	fg_pixel0 = TWWWPixelMap_LockPixel(in_fg_pixmap, slim_nil, slim_nil);
	bg_pixel0 = TWWWPixelMap_LockPixel(in_bg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	x_from = out_pixmap->fWidth - (out_pixmap->fWidth * in_current_percent) / 100;

	for (y = 0; y < out_pixmap->fHeight; y++) {
		current_pos = y * rowbytes + x_from * pixel_bytes;
		fg_width = out_pixmap->fWidth - x_from;
		bg_width = x_from;
		slim_memcpy(out_pixel0 + y * rowbytes, fg_pixel0 + current_pos, fg_width * pixel_bytes);
		slim_memcpy(out_pixel0 + y * rowbytes + fg_width * pixel_bytes, bg_pixel0 + y * rowbytes, bg_width * pixel_bytes);
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_bg_pixmap);
	TWWWPixelMap_UnlockPixel(in_fg_pixmap);

	TRect_SetXYWH(&out_update_region->fRect[0], 0, 0, out_pixmap->fWidth, out_pixmap->fHeight);
	out_update_region->fNumRects = 1;
#endif
}


void
TransitionOneCore(slim_int in_type, slim_int in_subtype, TColor in_fadeColor, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	switch(in_type){
	case SLIM_E_SMIL_TRANSITION_BARWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_LEFT_TO_RIGHT:
			TransitionBarWipeLeftToRight(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_TO_BOTTOM:
			TransitionBarWipeTopToBottom(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_BOXWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT:
			TransitionBoxWipeTopLeft(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_RIGHT:
			TransitionBoxWipeTopRight(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_BOTTOM_RIGHT:
			TransitionBoxWipeBottomRight(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_BOTTOM_LEFT:
			TransitionBoxWipeBottomLeft(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_IRISWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_RECTANGLE:
			TransitionIrisWipe_Rectangle(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		default:
			SLIM_ASSERT(slim_false);
		}
		break;
	case SLIM_E_SMIL_TRANSITION_ELLIPSEWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_CIRCLE:
			TransitionEllipseWipe_Circle(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		default:
			SLIM_ASSERT(slim_false);
		}
		break;
	case SLIM_E_SMIL_TRANSITION_SNAKEWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT_HORIZONTAL:
			TransitionSnakeWipe_TopLeftHorizontal(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT_VERTICAL:
			TransitionSnakeWipe_TopLeftVertical(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_CLOCKWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_CLOCK_WISE_TWELVE:
			TransitionClockWipe_ClockWiseTwelve(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_SLIDEWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_LEFT:
			TransitionSlideWipe_FromLeft(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_RIGHT:
			TransitionSlideWipe_FromRight(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_TOP:
			TransitionSlideWipe_FromTop(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_BOTTOM:
			TransitionSlideWipe_FromBottom(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_PUSHWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_LEFT:
			TransitionPushWipe_FromLeft(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_FADE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_CROSS_FADE:
			TransitionFade_Crossfade(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FADE_FROM_COLOR:
			TransitionFade_FadeFromColor(in_fadeColor, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FADE_TO_COLOR:
			TransitionFade_FadeToColor(in_fadeColor, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}


/* ugh! bad naming! */
static slim_pix TTransitionImageCtx_New(TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_pix in_trans_pix);
static slim_bool TTransitionImageCtx_Initialize(TTransitionImageCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_pix in_trans_pix);

static slim_pix
TransitionCtx_New(TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_pix in_trans_pix)
{
	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_img || TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animation);
	SLIM_ASSERT(!TSMILBox_IsEmbedAnimation(in_box));

	return TSMILPageMaker_Class(in_maker)->fTransitionCtxNewProc(in_maker, in_pix, in_box, in_trans_pix); 
}


static slim_pix
TTransitionCtx_DefaultNew(TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_pix in_trans_pix)
{
	switch(TSMILBox_SMIL_TKID(in_box)){
	case SLIM_TKID_SMILEL_img:
	case SLIM_TKID_SMILEL_animation:
		return TTransitionImageCtx_New(in_maker, in_pix, in_box, in_trans_pix);
		break;
	case SLIM_TKID_SMILEL_text:
	case SLIM_TKID_SMILEL_textstream:
		SLIM_ASSERT(slim_false);
#if 0
		return TTransitionTextCtx_New(in_maker, in_box, in_trans_pix);
#else
		return slim_pix_nil;
#endif
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_pix_nil;
		break;
	}
}


static slim_pix
TTransitionImageCtx_New(TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_pix in_trans_pix)
{
	slim_pix pix;
	TTransitionImageCtx *ctx;
	slim_bool res;
	pix = TSMILPageMaker_NewItem(in_maker, sizeof(TTransitionImageCtx));
	if(!pix)
		return slim_pix_nil;
	ctx = TSMILPageMaker_LockItem(in_maker, pix);
	res = TTransitionImageCtx_Initialize(ctx, in_maker, in_pix, in_box, in_trans_pix);
	TSMILPageMaker_UnlockItem(in_maker, pix);
	if(!res){
		TSMILPageMaker_RemoveItem(in_maker, pix);
		return slim_pix_nil;
	}
	return pix;
}


void
TTransitionCtx_BaseInitialize(TTransitionCtx *self, slim_pix in_trans_pix, TSMILPageMaker *in_maker, slim_int in_type, TransitionOneProc in_proc, TransitionPrepareProgressProc in_prep_proc, TransitionCtxFinalizeProc in_fin_proc)
{
	self->fTransitionPix = in_trans_pix;
	self->fActivePix = slim_pix_nil;
	self->fStartTick = self->fBaseTick = TSMILPageMaker_GetDocTickCount(in_maker);
	self->fFirstTime = slim_true;
	self->fPrevPercent = 0;
	self->fCtxType = in_type;
	self->fTransitionOneProc = in_proc; /* ugh! not consistent */
	self->fPrepareProgressProc = in_prep_proc;
	self->fFinalizeProc = in_fin_proc;
	self->fState = SLIM_E_SMIL_CTX_PREPARING;
	self->fIsTransIn = slim_true;
}


slim_pix
TPageDepot_DeleteDummyPageImage(TPageDepot *self, slim_pix in_page_image_pix)
{
	TDummyPageImage *dummy_page_image;
	slim_pix editor_pix;

	SLIM_ASSERT(in_page_image_pix != slim_pix_nil);

	dummy_page_image = TPageDepot_LockItem(self, in_page_image_pix);
	if (dummy_page_image->fBase.fImage) {
		TWWWImage_Delete(dummy_page_image->fBase.fImage);
	}
	editor_pix = TPageDepot_PageImageBoxPix(self, in_page_image_pix);
	TPageDepot_UnlockItem(self, in_page_image_pix);
	TPageDepot_UnchainItem(self, in_page_image_pix);
	TPageDepot_RemoveItem(self, in_page_image_pix);
	return editor_pix;
}


static void
TTransitionImageCtx_Finalize(TTransitionCtx *in_ctx, TSMILPageMaker *in_maker)
{
	TTransitionImageCtx *ctx = (TTransitionImageCtx *)in_ctx;
	TEditorItem_Image *image_elem;
	slim_pix editor_image_pix, image_element_pix;
	TPageImage *page_image;
	TSMILBox *box;
	TRect view_rect;

	if(!ctx->fDummyPageImage){
		SLIM_ASSERT((!TransitionImageCtx_HaveBG(ctx)) && (!TransitionImageCtx_HaveFG(ctx)));
		return;
	}
	box = TSMILPageMaker_LockItem(in_maker, ctx->fBase.fOutlinePix);
	if(box->uImageElement.fBase.fEditorElement){
		editor_image_pix = TPageDepot_PageImageBoxPix(TSMILPageMaker_PageDepot(in_maker), ctx->fDummyPageImage);
		page_image = TPageDepot_LocateItem(TSMILPageMaker_PageDepot(in_maker), ctx->fDummyPageImage);
		image_element_pix = page_image->fImageElement;
		TPageDepot_UnlocateItem(TSMILPageMaker_PageDepot(in_maker), ctx->fDummyPageImage);

		if(editor_image_pix){
			image_elem = TPageEditor_LocateItem(TSMILPageMaker_Editor(in_maker), editor_image_pix);
			image_elem->fPageImage = ctx->fOriginalPageImage;
			TPageEditor_UnlocateItem(TSMILPageMaker_Editor(in_maker), editor_image_pix);
		}else {
			SLIM_ASSERT(slim_false);
		}
		TPageDepot_DeleteDummyPageImage(TSMILPageMaker_PageDepot(in_maker), ctx->fDummyPageImage);
		ctx->fDummyPageImage = slim_pix_nil;

		page_image = TPageDepot_LocateItem(TSMILPageMaker_PageDepot(in_maker), ctx->fOriginalPageImage);
		page_image->fImageElement = image_element_pix;
		TPageDepot_UnlocateItem(TSMILPageMaker_PageDepot(in_maker), ctx->fOriginalPageImage);
		box->uImageElement.fPageImage = ctx->fOriginalPageImage;
	}else {
		TSMILPageMaker_DeletePageImageImmediate(in_maker, ctx->fOriginalPageImage);
	}

	TSMILPageMaker_GetMediaViewRect(in_maker, ctx->fBase.fOutlinePix, box, &view_rect);
	TBrowserPane_AWSInvalRect(TSMILPageMaker_Pane(in_maker), &view_rect);
	TSMILPageMaker_UnlockItem(in_maker, ctx->fBase.fOutlinePix);

	if(TransitionImageCtx_HaveFG(ctx)){
		SLIM_ASSERT(TransitionImageCtx_HaveBG(ctx));
		TWWWPixelMap_Finalize(&ctx->fForeground);
	}
	if(TransitionImageCtx_HaveBG(ctx)){
		TWWWPixelMap_Finalize(&ctx->fBase.fBackground);
	}
	TSMILPageMaker_FormatAll(in_maker);
}


static void
TTransitionCtx_Finalize(TTransitionCtx *in_ctx, TSMILPageMaker *in_maker)
{
	if(in_ctx->fFinalizeProc){
		in_ctx->fFinalizeProc(in_ctx, in_maker);
	}else {
		SLIM_ASSERT(slim_false);
	}
}


static slim_int
TSMILPageMaker_TransitionPrepareProgress(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box, slim_pix in_ctx_pix, TTransitionCtx *in_ctx)
{
	if(in_ctx->fPrepareProgressProc){
		if(!in_box->uImageElement.fBase.fEditorElement){
			SLIM_DP(("in_box_pix=%x", in_box_pix));
			return SLIM_POLL_DONE;
		}
		return in_ctx->fPrepareProgressProc(self, in_box_pix, in_box, in_ctx_pix, in_ctx);
	}else {
		SLIM_ASSERT(slim_false);
		return SLIM_POLL_ERROR;
	}
}


static slim_int
TSMILPageMaker_TransitionProgress(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box, slim_pix in_ctx_pix, TTransitionCtx *in_ctx, slim_int *out_sleep)
{
	slim_int res;

	*out_sleep = SLIM_INT_MAX;
	switch(in_ctx->fState){
	case SLIM_E_SMIL_CTX_PREPARING:
		TSMILPageMaker_FormatAll(self);
		SLIM_LOG_FUNCENTER(TSMILPageMaker, TransitionPrepareProgress, self, (""));
		res = TSMILPageMaker_TransitionPrepareProgress(self, in_box_pix, in_box, in_ctx_pix, in_ctx);
		SLIM_LOG_FUNCEXIT(("ret=%d", res));
		if(res == SLIM_POLL_DONE){
			in_ctx->fState = SLIM_E_SMIL_CTX_TRANSITIONING;
			*out_sleep = TSMILPageMaker_TransitionDecodeInterval(self);
			return SLIM_POLL_CONTINUE;
		} else if(res == SLIM_POLL_CONTINUE){
			*out_sleep = TSMILPageMaker_TransitionDecodeInterval(self);
			return SLIM_POLL_CONTINUE;
		} else if(res == SLIM_POLL_ERROR){
			return SLIM_POLL_ERROR;
		}else {
			SLIM_ASSERT(slim_false);
			return SLIM_POLL_ERROR;
		}
		break;
	case SLIM_E_SMIL_CTX_TRANSITIONING:
		res = TSMILPageMaker_Transition(self,in_box_pix, in_ctx); 
		*out_sleep = TSMILPageMaker_TransitionInterval(self);
		return res;
		break;
	default:
		return SLIM_POLL_ERROR;
	}
}

static void
TSMILPageMaker_RemoveFromActiveTransitions(TSMILPageMaker *self, slim_pix in_ctx_pix)
{

	TTransitionCtx *ctx;
	slim_pix active_pix;

	if (!self->fActiveTransitions) {
		return;
	}

	ctx = TSMILPageMaker_LocateItem(self, in_ctx_pix);
	active_pix = ctx->fActivePix;
	TSMILPageMaker_UnlocateItem(self, in_ctx_pix);

	if(!active_pix)
		return ;

	SLIM_ASSERT(self->fActiveTransitions);

	TSMILPageMaker_RemoveItem(self, active_pix);
	if(!TSMILPageMaker_FirstChild(self, self->fActiveTransitions)){
		TSMILPageMaker_RemoveItem(self, self->fActiveTransitions);
		self->fActiveTransitions = slim_pix_nil;
	}
	return;
}

void
TSMILPageMaker_TransStopAndFinalize(TSMILPageMaker *self, TSMILBox *in_box)
{
	TTransitionCtx *ctx;
	slim_pix pix;
	pix = in_box->uMediaElement.fTransitionCtxPix;
	if(!pix)
		return ;
	TSMILPageMaker_RemoveFromActiveTransitions(self, pix);
	ctx = TSMILPageMaker_LockItem(self, pix);
	TTransitionCtx_Finalize(ctx, self);
	TSMILPageMaker_UnlockItem(self, pix);
	TSMILPageMaker_RemoveItem(self, pix);
	in_box->uMediaElement.fTransitionCtxPix = slim_pix_nil;
}

void
TSMILPageMaker_TransitionRemoveCtx(TSMILPageMaker *self, slim_pix in_box_pix, slim_pix in_timer_target, slim_pix in_timer_pix)
{
	TSMILBox *box;

	if (in_timer_target == in_box_pix) {
		box = TSMILPageMaker_LockItem(self, in_box_pix);
		TSMILPageMaker_TransStopAndFinalize(self, box);
		TSMILPageMaker_UnlockItem(self, in_box_pix);
		TSMILPageMaker_RemoveTimer(self, in_timer_pix);
	}
}


static slim_int
TSMILPageMaker_ExpireTransitionX(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box, slim_pix in_ctx_pix, TTransitionCtx *in_ctx) 
{
	slim_int res, sleep;
	SLIM_LOG_FUNCENTER(TSMILPageMaker, TransitionProgress, self, (""));
	res = TSMILPageMaker_TransitionProgress(self,in_box_pix, in_box, in_ctx_pix, in_ctx, &sleep); 
	SLIM_LOG_FUNCEXIT(("ret=%d sleep=%d", res, sleep));
	if(res == SLIM_POLL_CONTINUE){
		if(!TSMILPageMaker_RegisterTimer(self, in_box_pix, in_box, sleep, SLIM_SMILTIMER_TRANSITION)){
			TSMILPageMaker_RemoveFromActiveTransitions(self, in_ctx_pix);
			TTransitionCtx_Finalize(in_ctx, self);
			TSMILPageMaker_SetError(self, SLIM_SMILMAKER_ERROR_NOMEM);
			return SLIM_POLL_ERROR;
		}
		return SLIM_POLL_CONTINUE;
	}else if(res == SLIM_POLL_DONE){
		TSMILPageMaker_RemoveFromActiveTransitions(self, in_ctx_pix);
		TTransitionCtx_Finalize(in_ctx, self);
		
		/*TSMILPageMaker_TransitionCtxFinalize(self, in_pix, in_box);*/
		return SLIM_POLL_DONE;
	}else if(res == SLIM_POLL_ERROR){
		TSMILPageMaker_RemoveFromActiveTransitions(self, in_ctx_pix);
		TTransitionCtx_Finalize(in_ctx, self);
		return SLIM_POLL_ERROR;
	}else {
		SLIM_ASSERT(slim_false);
	}
	return SLIM_POLL_ERROR;
}


slim_bool
TSMILPageMaker_ExpireTransition(TSMILPageMaker *self, slim_pix in_box_pix)
{
	slim_int res;
	TSMILBox *box = TSMILPageMaker_LockItem(self, in_box_pix);
	TTransitionCtx *ctx;
	
	if(!box->uMediaElement.fTransitionCtxPix){
		TSMILPageMaker_UnlockItem(self, in_box_pix);
		return slim_true;
	}
	ctx = TSMILPageMaker_LockItem(self, box->uMediaElement.fTransitionCtxPix);

	res = TSMILPageMaker_ExpireTransitionX(self, in_box_pix, box, box->uMediaElement.fTransitionCtxPix, ctx);

	TSMILPageMaker_UnlockItem(self, box->uMediaElement.fTransitionCtxPix);

	if (res == SLIM_POLL_DONE || res == SLIM_POLL_ERROR) {
		box->uMediaElement.fTransitionCtxPix = slim_pix_nil;
	}

	TSMILPageMaker_UnlockItem(self, in_box_pix);
	return slim_true;
}


static slim_pix
TPageEditor_ItemImageFromEditorImageElement(TPageEditor *self, slim_pix in_element_pix)
{
	TEditorItem *box, *element;
	slim_pix image_item_pix;

	element = TPageEditor_LocateItem(self, in_element_pix);
	SLIM_ASSERT(element->uObject.fType->fID == SLIM_EDITOR_TYPEID_ELEMENT);
	box = TPageEditor_LocateItem(self, element->uElement.fBox);
	SLIM_ASSERT(box->uObject.fType->fID == SLIM_EDITOR_TYPEID_INLINE);
	image_item_pix = box->uInline.fParagraphItem;
	TPageEditor_UnlocateItem(self, element->uElement.fBox);
	TPageEditor_UnlocateItem(self, in_element_pix);

	return image_item_pix;
}


static slim_bool
TSMILPageMaker_SwapImage(TSMILPageMaker *self, slim_pix in_image_elem_pix, slim_pix in_dummy_pix)
{
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	slim_pix image_item_pix;
	TEditorItem *image_item;
	TPageImage *page_image;

	image_item_pix = TPageEditor_ItemImageFromEditorImageElement(editor, in_image_elem_pix);
	if(!image_item_pix)
		return slim_false;

	image_item = TPageEditor_LockItem(editor, image_item_pix);
	SLIM_ASSERT(image_item->uObject.fType->fID == SLIM_EDITOR_TYPEID_IMAGE);
	image_item->uImage.fPageImage = in_dummy_pix;
	TPageEditor_UnlockItem(editor, image_item_pix);
	page_image = TPageDepot_LocateItem(TSMILPageMaker_PageDepot(self), in_dummy_pix);
	page_image->fImageElement = in_image_elem_pix;
	TPageDepot_UnlocateItem(TSMILPageMaker_PageDepot(self), in_dummy_pix);
	return slim_true;

}

static slim_bool
TSMILPageMaker_SwapImageToBoxDummy(TSMILPageMaker *self, slim_pix in_elem_pix, TSMILBox *in_box)
{
	TTransitionImageCtx *trans_img_ctx;
	slim_pix dummy_pix;

	trans_img_ctx = TSMILPageMaker_LocateItem(self, in_box->uMediaElement.fTransitionCtxPix);
	dummy_pix = trans_img_ctx->fDummyPageImage;
	TSMILPageMaker_UnlocateItem(self, in_box->uMediaElement.fTransitionCtxPix);

	return TSMILPageMaker_SwapImage(self, in_box->uImageElement.fEditorImageElement, dummy_pix);
}


static void
TransOutBarWipeLeftToRight(TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TransitionBarWipeLeftToRight(SLIM_COLOR_TRANSPARENT, in_bg_pixmap, in_fg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
}


static void
TransOutBarWipeTopToBottom(TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TransitionBarWipeTopToBottom(SLIM_COLOR_TRANSPARENT, in_bg_pixmap, in_fg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
}

static void
TransOutBoxWipeTopLeft(TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TransitionBoxWipeTopLeft(SLIM_COLOR_TRANSPARENT, in_bg_pixmap, in_fg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
}

static void
TransOutBoxWipeTopRight(TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TransitionBoxWipeTopRight(SLIM_COLOR_TRANSPARENT, in_bg_pixmap, in_fg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
}

static void
TransOutBoxWipeBottomRight(TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TransitionBoxWipeBottomRight(SLIM_COLOR_TRANSPARENT, in_bg_pixmap, in_fg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
}

static void
TransOutBoxWipeBottomLeft(TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TransitionBoxWipeBottomLeft(SLIM_COLOR_TRANSPARENT, in_bg_pixmap, in_fg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
}

static void
TransOutClockWipeClockWiseTwelve(TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TransitionClockWipe_ClockWiseTwelve(SLIM_COLOR_TRANSPARENT, in_bg_pixmap, in_fg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
}

static void
TransOutEllipseWipeCircle(TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TransitionEllipseWipe_Circle(SLIM_COLOR_TRANSPARENT, in_bg_pixmap, in_fg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
}

static void
TransOutIrisWipeRectangle(TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TransitionIrisWipe_Rectangle(SLIM_COLOR_TRANSPARENT, in_bg_pixmap, in_fg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
}

static void
TransOutSlideWipeFromLeft(TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TransOutSlideWipe_FromLeft(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
}

static void
TransOutSlideWipeFromRight(TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TransOutSlideWipe_FromRight(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
}

static void
TransOutSlideWipeFromTop(TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TransOutSlideWipe_FromTop(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
}

static void
TransOutSlideWipeFromBottom(TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TransOutSlideWipe_FromBottom(SLIM_COLOR_TRANSPARENT, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
}

static void
TransOutPushWipeFromLeft(TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TransitionPushWipe_FromLeft(SLIM_COLOR_TRANSPARENT, in_bg_pixmap, in_fg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
}

static void
TransOutSnakeWipeTopLeftHorizontal(TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TransitionSnakeWipe_TopLeftHorizontal(SLIM_COLOR_TRANSPARENT, in_bg_pixmap, in_fg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
}

static void
TransOutSnakeWipeTopLeftVertical(TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TransitionSnakeWipe_TopLeftVertical(SLIM_COLOR_TRANSPARENT, in_bg_pixmap, in_fg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
}

static void
TransOutFadeFadeFromColor(TColor in_fadeColor, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TransitionFade_FadeFromColor(in_fadeColor, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
}

static void
TransOutFadeFadeToColor(TColor in_fadeColor, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TransitionFade_FadeToColor(in_fadeColor, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
}


static void
Transition_DissolvePattern(slim_int *out_pattern, slim_int in_percent)
{
	/* 7.7 is 100/13 */
	slim_memset(out_pattern, 0, 13*sizeof(slim_int));
	out_pattern[8] = 1;
	if(in_percent > 7.7)
		out_pattern[0] = 1;
	if(in_percent > 7.7*2)
		out_pattern[2] = 1;
	if(in_percent > 7.7*3)
		out_pattern[7] = 1;
	if(in_percent > 7.7*4)
		out_pattern[12] = 1;
	if(in_percent > 7.7*5)
		out_pattern[9] = 1;
	if(in_percent > 7.7*6)
		out_pattern[4] = 1;
	if(in_percent > 7.7*7)
		out_pattern[1] = 1;
	if(in_percent > 7.7*8)
		out_pattern[11] = 1;
	if(in_percent > 7.7*9)
		out_pattern[6] = 1;
	if(in_percent > 7.7*10)
		out_pattern[3] = 1;
	if(in_percent > 7.7*11)
		out_pattern[10] = 1;
	if(in_percent > 7.7*12)
		out_pattern[5] = 1;
}


static void
TransOutFadeCrossDissolve_c32(TColor in_fadeColor, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_word *bg_pixel0, *out_pixel0;
	slim_word *out, *bg;
	slim_int x, y, i;
	slim_int current_pos;
	slim_int current_row;
	slim_int pattern[13];

	SLIM_ASSERT(out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB32 ||
				out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB32);
	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	TWWWPixelMap_CopyAllToSameType(in_fg_pixmap, out_pixmap);
	bg_pixel0 = TWWWPixelMap_LockPixel(in_bg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	Transition_DissolvePattern(pattern, in_current_percent);
	i = 0;
	for (y = 0; y < out_pixmap->fHeight; y++) {
		current_row = y * out_pixmap->fWidth;
		for (x = 0; x < out_pixmap->fWidth; x++) {
			i++;
			current_pos = current_row + x;
			out = (slim_word *)(out_pixel0 + current_pos);
			bg = (slim_word *)(bg_pixel0 + current_pos);
			if (pattern[i % 13]) {
				*out = *bg;
			} else {
				/* do nothing */
			}
		}
	}
	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_bg_pixmap);
}


static void
TransOutFadeCrossDissolve_c16(TColor in_fadeColor, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	slim_byte *bg_pixel0, *out_pixel0;
	slim_half *out, *bg;
	slim_int rowbytes;
	slim_int pixel_bytes;
	slim_int x, y, i;
	slim_int current_pos;
	slim_int current_row;
	slim_int pattern[13];

	SLIM_ASSERT(out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB16 ||
		    out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGAB16);
	SLIM_ASSERT(in_prev_percent <= 100 && in_prev_percent >= 0);
	SLIM_ASSERT(in_current_percent <= 100 && in_current_percent >= 0);
	if (in_prev_percent > in_current_percent) {
		SLIM_ASSERT_MSG(slim_false, "prev_percent > current_percent");
		return;
	}

	pixel_bytes = 2;
	rowbytes = SLIM_ROUNDUP_P2(out_pixmap->fWidth * pixel_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN);

	TWWWPixelMap_CopyAllToSameType(in_fg_pixmap, out_pixmap);
	bg_pixel0 = TWWWPixelMap_LockPixel(in_bg_pixmap, slim_nil, slim_nil);
	out_pixel0 = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	Transition_DissolvePattern(pattern, in_current_percent);
	i = 0;
	for (y = 0; y < out_pixmap->fHeight; y++) {
		current_row = y * rowbytes;
		for (x = 0; x < out_pixmap->fWidth; x++) {
			i++;
			current_pos = current_row + x * pixel_bytes;
			out = (slim_half *)(out_pixel0 + current_pos);
			bg = (slim_half *)(bg_pixel0 + current_pos);
			if (pattern[i % 13]) {
				*out = *bg;
			} else {
				/* do nothing */
			}
		}
	}

	TWWWPixelMap_UnlockPixel(out_pixmap);
	TWWWPixelMap_UnlockPixel(in_bg_pixmap);
}


static void
TransOutFadeCrossFade(TColor in_fadeColor, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{
	TRect_SetXYWH(&out_update_region->fRect[0], 0, 0, out_pixmap->fWidth, out_pixmap->fHeight);
	out_update_region->fNumRects = 1;

#ifdef SLIM_CONFIG_SMIL_DISSOLVE
	if (out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB32 ||
		out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGB32) {
		TransOutFadeCrossDissolve_c32(in_fadeColor, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
		return;
	}
	if (out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB16 ||
		out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_RGAB16) {
		TransOutFadeCrossDissolve_c16(in_fadeColor, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
		return;
	}

	SLIM_ASSERT_MSG(slim_false, "unsupported color type");
	return;
#else
	SLIM_ASSERT_MSG(slim_false, "unsupported");
#endif
}


/* the same as TransitionOneCore */
void
TransOutOneCore(slim_int in_type, slim_int in_subtype, TColor in_fadeColor, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap  *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region)
{

	switch(in_type){
	case SLIM_E_SMIL_TRANSITION_BARWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_LEFT_TO_RIGHT:
			TransOutBarWipeLeftToRight(in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_TO_BOTTOM:
			TransOutBarWipeTopToBottom(in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_BOXWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT:
			TransOutBoxWipeTopLeft(in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_RIGHT:
			TransOutBoxWipeTopRight(in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_BOTTOM_RIGHT:
			TransOutBoxWipeBottomRight(in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_BOTTOM_LEFT:
			TransOutBoxWipeBottomLeft(in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_IRISWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_RECTANGLE:
			TransOutIrisWipeRectangle(in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		default:
			SLIM_ASSERT(slim_false);
		}
		break;
	case SLIM_E_SMIL_TRANSITION_ELLIPSEWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_CIRCLE:
			TransOutEllipseWipeCircle(in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		default:
			SLIM_ASSERT(slim_false);
		}
		break;
	case SLIM_E_SMIL_TRANSITION_SNAKEWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT_HORIZONTAL:
			TransOutSnakeWipeTopLeftHorizontal(in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT_VERTICAL:
			TransOutSnakeWipeTopLeftVertical(in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_CLOCKWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_CLOCK_WISE_TWELVE:
			TransOutClockWipeClockWiseTwelve(in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_SLIDEWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_LEFT:
			TransOutSlideWipeFromLeft(in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_RIGHT:
			TransOutSlideWipeFromRight(in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_TOP:
			TransOutSlideWipeFromTop(in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_BOTTOM:
			TransOutSlideWipeFromBottom(in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_PUSHWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_LEFT:
			TransOutPushWipeFromLeft(in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_FADE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_CROSS_FADE:
			TransOutFadeCrossFade(in_fadeColor, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FADE_FROM_COLOR:
			TransOutFadeFadeFromColor(in_fadeColor, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FADE_TO_COLOR:
			TransOutFadeFadeToColor(in_fadeColor, in_fg_pixmap, in_bg_pixmap, out_pixmap, in_prev_percent, in_current_percent, out_update_region);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}


static void
TTransOutImageCtx_Finalize(TTransitionCtx *in_ctx, TSMILPageMaker *in_maker)
{
	TPageEditor *editor;
	TSMILBox *box;
	TTransitionImageCtx *ctx = (TTransitionImageCtx *)in_ctx;
	slim_pix editor_image_pix, image_element_pix;
	TPageImage *page_image;
	TEditorItem_Image *image_elem;

	SLIM_DP(("transout finalize"));

	if(!ctx->fDummyPageImage){
		SLIM_ASSERT((!TransitionImageCtx_HaveBG(ctx)) && (!TransitionImageCtx_HaveFG(ctx)));
		return;
	}

	editor = TSMILPageMaker_Editor(in_maker);
	box = TSMILPageMaker_LockItem(in_maker, ctx->fBase.fOutlinePix);

	if(box->uMediaElement.fBase.fEditorElement){
		if(TSMILPageMaker_IsAnchor(in_maker, ctx->fBase.fOutlinePix)){
			slim_pix parent_pix;
			TSMILBox *parent_box;
			parent_pix = TSMILPageMaker_ParentItem(in_maker, ctx->fBase.fOutlinePix);
			parent_box = TSMILPageMaker_LockItem(in_maker, parent_pix);
			TPageEditor_LoseFocusTarget(TSMILPageMaker_Editor(in_maker), parent_box->uElement.fBase.fEditorElement);
			TSMILPageMaker_UnlockItem(in_maker, parent_pix);
		}
		if (!TPageEditor_HideBox(editor, box->uMediaElement.fBase.fEditorElement)) {
			TSMILPageMaker_SetError(in_maker, SLIM_SMILMAKER_ERROR_NOMEM);
		}
		editor_image_pix = TPageDepot_PageImageBoxPix(TSMILPageMaker_PageDepot(in_maker), ctx->fDummyPageImage);
		page_image = TPageDepot_LocateItem(TSMILPageMaker_PageDepot(in_maker), ctx->fDummyPageImage);
		image_element_pix = page_image->fImageElement;
		TPageDepot_UnlocateItem(TSMILPageMaker_PageDepot(in_maker), ctx->fDummyPageImage);

		if(editor_image_pix){
			image_elem = TPageEditor_LocateItem(TSMILPageMaker_Editor(in_maker), editor_image_pix);
			image_elem->fPageImage = ctx->fOriginalPageImage;
			TPageEditor_UnlocateItem(TSMILPageMaker_Editor(in_maker), editor_image_pix);
		} else {
			SLIM_ASSERT(slim_false);
		}
		TPageDepot_DeleteDummyPageImage(TSMILPageMaker_PageDepot(in_maker), ctx->fDummyPageImage);
		ctx->fDummyPageImage = slim_pix_nil;

		page_image = TPageDepot_LocateItem(TSMILPageMaker_PageDepot(in_maker), ctx->fOriginalPageImage);
		page_image->fImageElement = image_element_pix;
		TPageDepot_UnlocateItem(TSMILPageMaker_PageDepot(in_maker), ctx->fOriginalPageImage);
		box->uImageElement.fPageImage = ctx->fOriginalPageImage;
	}
	TSMILPageMaker_DeletePageImageImmediate(in_maker, ctx->fOriginalPageImage);
	TSMILPageMaker_NeedFormatAll(in_maker);
	TSMILPageMaker_RemoveChildAnimates(in_maker, ctx->fBase.fOutlinePix, box);

	if(TransitionImageCtx_HaveFG(ctx)){
		SLIM_ASSERT(TransitionImageCtx_HaveBG(ctx));
		TWWWPixelMap_Finalize(&ctx->fForeground);
	}
	if(TransitionImageCtx_HaveBG(ctx)){
		TWWWPixelMap_Finalize(&ctx->fBase.fBackground);
	}
	TSMILPageMaker_UnlockItem(in_maker, ctx->fBase.fOutlinePix);
}

static slim_bool TSMILPageMaker_TransOutImagePrepareForeground(TSMILPageMaker *self, TWWWPixelMap *out_pixmap, TWWWImage in_image);
static slim_bool TSMILPageMaker_TransOutImagePrepareBackground(TSMILPageMaker *self, TWWWPixelMap *out_pixmap, TWWWImage in_image);

static TWWWPixelMap *
TWWWImage_LockCurPixelMap(TWWWImage in_image)
{
	iTWWWImage *i_image;
	TWWWPixelMap *res;
	i_image = TWWWImage_Lock(in_image);
	res = TWWWImage_LockPixelMap(in_image, i_image->fCurFrame);
	TWWWImage_Unlock(in_image);
	return res;
}

static void
TWWWImage_UnlockCurPixelMap(TWWWImage in_image)
{
	iTWWWImage *i_image;
	i_image = TWWWImage_Lock(in_image);
	TWWWImage_UnlockPixelMap(in_image, i_image->fCurFrame);
	TWWWImage_Unlock(in_image);
}


static void TWWWPixelMap_CopyAllToDifferentType(TWWWPixelMap *self, TWWWPixelMap *out_pixmap);

static slim_bool
TPageDepot_CopyToDummyPageImage(TPageDepot *self, slim_pix in_page_image_pix, TWWWImage in_image)
{
	TPageImage *page_image;
	TDummyPageImage *dummy_page;
	TWWWImage image;
	TWWWPixelMap *map, *res_map, *dummy_pixmap;
	iTWWWImage *img;
	slim_bool res;

#if 0
	page_image = TPageDepot_LockItem(self, in_page_image_pix);
	image = page_image->fImage;
	TPageDepot_UnlockItem(self, in_page_image_pix);

	res_map = TWWWImage_LockCurPixelMap(image);
	map = TWWWImage_LockCurPixelMap(in_image);

	SLIM_ASSERT(map->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED);
	res = TWWWPixelMap_InitializePixelMap(res_map, map->fPixelMapType, map->fWidth, map->fHeight, map);
#else
	page_image = TPageDepot_LockItem(self, in_page_image_pix);
	image = page_image->fImage;
	TPageDepot_UnlockItem(self, in_page_image_pix);

	res_map = TWWWImage_LockCurPixelMap(image);
	map = TWWWImage_LockCurPixelMap(in_image);

	SLIM_ASSERT(map->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED);
	res = TWWWImage_AppendFirstFrame(image, SLIM_WWWIMAGE_SRC_ARGB32, map->fWidth, map->fHeight);
	res_map->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	if (res) {
		res = TWWWImage_Optimize(image);
	}

	dummy_pixmap = TWWWImage_LockPixelMap(image, 0);
	TWWWPixelMap_CopyAllToDifferentType(map, dummy_pixmap);
	TWWWImage_Unlock(image);
#endif

	if(res){
		img = TWWWImage_Lock(image);
		img->fFrames = 1;
		img->fWidth = res_map->fWidth;
		img->fHeight = res_map->fHeight;
		TWWWImage_Unlock(image);
	}

	TWWWImage_UnlockCurPixelMap(in_image);
	TWWWImage_UnlockCurPixelMap(image);


	if(res){
		page_image = TPageDepot_LockItem(self, in_page_image_pix);
		dummy_page = (TDummyPageImage*)page_image;
		dummy_page->fPrepared = slim_true;
		TPageDepot_UnlockItem(self, in_page_image_pix);
	}

	return res;
}

static slim_bool
TSMILPageMaker_PrepareDummyPage2(TSMILPageMaker *self, TTransitionImageCtx *in_img_ctx)
{
	TPageDepot *depot = TSMILPageMaker_PageDepot(self);
	return TPageDepot_CopyToDummyPageImage(depot, in_img_ctx->fDummyPageImage, 
				   TPageDepot_PageImageToWWWImage(depot, in_img_ctx->fOriginalPageImage));
}

static slim_bool TWWWImage_IsDecoded(TWWWImage self);
static slim_int
TSMILPageMaker_TransOutImagePrepareProgress(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box, slim_pix in_ctx_pix, TTransitionCtx *in_ctx)
{
	TTransitionImageCtx *img_ctx;
	TWWWImage image;
	TPageInclusion_Image *image_incl;
	slim_bool res;

	img_ctx = (TTransitionImageCtx*)in_ctx;

	image_incl = TPageDepot_LocateItem(TSMILPageMaker_PageDepot(self), TPageDepot_ParentItem(TSMILPageMaker_PageDepot(self), img_ctx->fOriginalPageImage));
	image = image_incl->fImage;
	TPageDepot_UnlocateItem(TSMILPageMaker_PageDepot(self), TPageDepot_ParentItem(TSMILPageMaker_PageDepot(self), img_ctx->fOriginalPageImage));

	if (!TWWWImage_IsDecoded(image)) {
		TPageDepot_StartImageDecode(TSMILPageMaker_PageDepot(self), img_ctx->fOriginalPageImage);
		return SLIM_POLL_CONTINUE;
	}

	/* stop decoding */
	image_incl->fState = SLIM_IMAGEINC_DORMANT;

	if(!TSMILPageMaker_TransitionImageCtxEditorImageReady(self, img_ctx, in_box)){
		if(!TWWWImage_Optimize(image))
			return SLIM_POLL_ERROR;
		if(!TSMILPageMaker_PrepareDummyPage2(self, img_ctx)){
			return SLIM_POLL_ERROR;
		}
	}

	if(!TSMILPageMaker_TransOutImagePrepareForeground(self, &img_ctx->fForeground, image)){
		return SLIM_POLL_ERROR;
	}

	if(!TSMILPageMaker_TransOutImagePrepareBackground(self, &img_ctx->fBase.fBackground, image)){
		TWWWPixelMap_Finalize(&img_ctx->fForeground);
		return SLIM_POLL_ERROR;
	}

	res = TSMILPageMaker_SwapImageToBoxDummy(self, in_box->uImageElement.fEditorImageElement, in_box);
	SLIM_ASSERT_MSG(res, "nerver failed, why?");

	TransitionImageCtx_SetFG(img_ctx);
	TransitionImageCtx_SetBG(img_ctx);

	return SLIM_POLL_DONE;
}


void
TSMILPageMaker_GetMediaViewRect(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TRect *out_rect)
{
	TPageEditor *editor;
	TPageDepot *depot;
	TEditorItem_Image *editor_image;
	TRect r;
	slim_pix image_box_pix;

	depot = TSMILPageMaker_PageDepot(self);
	editor = TSMILPageMaker_Editor(self);

	image_box_pix = TPageDepot_PageImageBoxPix(depot, in_box->uImageElement.fPageImage);
	editor_image = TPageEditor_LocateItem(editor, image_box_pix);
	TRect_SetRect(out_rect, &editor_image->fRect);
	TPageEditor_UnlocateItem(editor, image_box_pix);

	TSMILPageMaker_MediaGetRect(self, in_box, &r);
	out_rect->fX = r.fX;
	out_rect->fY = r.fY;
}


void
TTransitionUpdateRegion_Adjust(TTransitionUpdateRegion *self, slim_int in_orig_width, slim_int in_orig_height, TRect *in_dest_rect)
{
	slim_int i;

	if (in_orig_width == in_dest_rect->fWidth && in_orig_height == in_dest_rect->fHeight) {
		for (i = 0; i < self->fNumRects; i++) {
			TRect_Offset(&self->fRect[i], in_dest_rect->fX, in_dest_rect->fY);
		}
		return;
	}

	for (i = 0; i < self->fNumRects; i++) {
		self->fRect[i].fX = (self->fRect[i].fX * in_dest_rect->fWidth) / in_orig_width;
		self->fRect[i].fY = (self->fRect[i].fY * in_dest_rect->fHeight) / in_orig_height;
		self->fRect[i].fWidth = (self->fRect[i].fWidth * in_dest_rect->fWidth) / in_orig_width;
		self->fRect[i].fHeight = (self->fRect[i].fHeight * in_dest_rect->fHeight) / in_orig_height;
		TRect_Offset(&self->fRect[i], in_dest_rect->fX, in_dest_rect->fY);

		/* ugh! */
		self->fRect[i].fX -= 1;
		self->fRect[i].fY -= 1;
		self->fRect[i].fWidth += 2;
		self->fRect[i].fHeight += 2;
	}
}


/* the same as TTransitionImageCtx_TransitionOne */ 
static slim_int
TTransOutImageCtx_TransOutOne(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	TRect view_rect;
	TWWWImage image;
	TWWWPixelMap *editor_pix_map;
	iTWWWImage *i_image;
	TTransitionImageCtx *img_ctx = (TTransitionImageCtx*)self;
	slim_int type, subtype;
	TColor fadeColor;
	TTransitionUpdateRegion update_region;

	if(!in_box->uImageElement.fBase.fEditorElement){
		SLIM_DP(("deb0, %d", in_pix));
		return SLIM_E_OK;
	}
		image = TSMILPageMaker_BoxToWWWImage(in_maker, in_pix, in_box);
	if(!image){
		SLIM_ASSERT_MSG(slim_false, "what's going on?");
		return SLIM_E_OK;
	}
	if(self->fPrevPercent == 0){
		if(!TWWWImage_Optimize(image))
			return SLIM_E_GENERIC;
		i_image = TWWWImage_Lock(image);
		editor_pix_map = TWWWImage_LockPixelMap(image, i_image->fCurFrame);
		editor_pix_map->fPixelMapFlag &=  ~SLIM_WWWPIXMAP_FLAG_ALLOPAQUE;
		TWWWImage_UnlockPixelMap(image, i_image->fCurFrame);
		TWWWImage_Unlock(image);
	}


	i_image = TWWWImage_Lock(image);
	editor_pix_map = TWWWImage_LockPixelMap(image, i_image->fCurFrame);

	TSMILPageMaker_PeekTypeSubType(in_maker, &img_ctx->fBase, &type, &subtype);
	TSMILPageMaker_PeekFadeColor(in_maker, &img_ctx->fBase, &fadeColor);

	update_region.fNumRects = 0;
	TransOutOneCore(type, subtype, fadeColor, &img_ctx->fForeground, &img_ctx->fBase.fBackground, editor_pix_map,  img_ctx->fBase.fPrevPercent, in_cur_percent, &update_region);

	TWWWImage_UnlockPixelMap(image, i_image->fCurFrame);
	TWWWImage_Unlock(image);

#ifdef SLIM_CONFIG_SMIL_OPTIMIZE_INVAL_RECT
	{
		slim_int i;
		TRect inval_rect;

		if (update_region.fNumRects == 0) {
			return SLIM_E_OK;
		}
		TSMILPageMaker_GetMediaViewRect(in_maker, in_pix, in_box, &view_rect);
		TTransitionUpdateRegion_Adjust(&update_region, TWWWImage_Width(image), TWWWImage_Height(image), &view_rect);

		for (i = 0; i < update_region.fNumRects; i++) {
			TRect_SetRect(&inval_rect, &update_region.fRect[i]);
			TBrowserPane_AWSInvalRect(TSMILPageMaker_Pane(in_maker), &inval_rect);
		}
	}
#else
	TSMILPageMaker_MediaGetRect(in_maker, in_box, &view_rect);
	TBrowserPane_AWSInvalRect(TSMILPageMaker_Pane(in_maker), &view_rect);
#endif
	
	return SLIM_E_OK;
}


static slim_pix
TransOutImageCtx_New(TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_pix in_trans_pix)
{
	slim_pix pix;
	TTransitionImageCtx *ctx;
	TransitionOneProc  proc;
	slim_int type, subtype;

	pix = TTransitionImageCtx_New(in_maker, in_pix, in_box, in_trans_pix);
	if(!pix)
		return slim_pix_nil;

	TSMILPageMaker_TransitionPeekTypeSubType(in_maker, in_trans_pix, &type, &subtype);
	TransitionOneProc_Find(type, subtype, &proc, slim_false);
	ctx = TSMILPageMaker_LocateItem(in_maker, pix);
	ctx->fBase.fIsTransIn = slim_false;
	ctx->fBase.fTransitionOneProc = proc;
	ctx->fBase.fPrepareProgressProc = TSMILPageMaker_TransOutImagePrepareProgress;
	ctx->fBase.fFinalizeProc = TTransOutImageCtx_Finalize;
	TSMILPageMaker_UnlocateItem(in_maker, pix);
	return pix;
}


static slim_pix
TransOutCtx_New(TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_pix in_trans_pix)
{
	switch(TSMILBox_SMIL_TKID(in_box)){
	case SLIM_TKID_SMILEL_img:
	case SLIM_TKID_SMILEL_animation:
		return TransOutImageCtx_New(in_maker, in_pix, in_box, in_trans_pix);
		break;
	case SLIM_TKID_SMILEL_text:
	case SLIM_TKID_SMILEL_textstream:
		SLIM_ASSERT(slim_false);
#if 0
		return TTransitionTextCtx_New(in_maker, in_box, in_trans_pix);
#else
		return slim_pix_nil;
#endif
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_pix_nil;
		break;
	}
}

static slim_bool
TSMILPageMaker_PrepareTransOut(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_pix in_trans_pix)
{
	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_img || TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animation);
	SLIM_ASSERT(!in_box->uMediaElement.fTransitionCtxPix); 
	in_box->uMediaElement.fTransitionCtxPix = TransOutCtx_New(self, in_pix, in_box, in_trans_pix);
	return (slim_pix_nil != in_box->uMediaElement.fTransitionCtxPix);
}

static slim_int
iTWWWImage_PixelMapToType(iTWWWImage *in_i_image, TWWWPixelMap *in_map)
{
	TWWWImageClass *img_class;
	slim_int res;
	img_class = in_i_image->fClass;
	res = in_map->fPixelMapType;
	if(!(in_map->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED)){
		res = img_class->fPixelMapTypeTo[res].fNativePixelMapType;
	}
	return res;
}

static slim_int
TWWWImage_ToType(TWWWImage in_image)
{
	TWWWPixelMap *map;
	slim_int cur_frame;
	iTWWWImage *i_img;
	slim_int type;

	i_img = TWWWImage_Locate(in_image);
	cur_frame = i_img->fCurFrame;
	TWWWImage_Unlocate(in_image);
	map = TWWWImage_LockPixelMap(in_image, cur_frame);
	type = iTWWWImage_PixelMapToType(i_img, map);

	TWWWImage_UnlockPixelMap(in_image, cur_frame);

	return type;
}


static slim_bool
TSMILPageMaker_TransOutImagePrepareBackground(TSMILPageMaker *self, TWWWPixelMap *out_pixmap, TWWWImage in_image)
{
	TRect r;
	iTWWWImage *i_image;
	i_image = TWWWImage_Lock(in_image);
	TWWWPixelMap_Initialize(out_pixmap, &TSMILPageMaker_PageDepot(self)->fClass->fWWWPixelMapClassPool);
	TWWWPixelMap_SetType(out_pixmap, TWWWImage_ToType(in_image));
	TWWWPixelMap_SetSize(out_pixmap, i_image->fWidth, i_image->fHeight);
	if(!TWWWPixelMap_AllocPixels(out_pixmap)){
		TWWWImage_Unlock(in_image);
		TWWWPixelMap_Finalize(out_pixmap);
		return slim_false;
	}
	
	TRect_SetXYWH(&r, 0, 0, i_image->fWidth, i_image->fHeight);
	TWWWImage_Unlock(in_image);
	TWWWPixelMap_FillRectTransp(out_pixmap, &r);
	out_pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_OPTIMIZED;
	return slim_true;
}

/* ugh! the same as TSMILPageMaker_PrepareForeground */
static slim_bool
TPageDepot_DuplicatePixelMapFromWWWImage(TPageDepot *self, TWWWPixelMap *out_pixmap, TWWWImage in_image)
{
	TWWWPixelMap *map;
	iTWWWImage *i_image;
	slim_int to_type;
	slim_bool res;

	i_image = TWWWImage_Lock(in_image);
	map = TWWWImage_LockPixelMap(in_image, i_image->fCurFrame);


	to_type = iTWWWImage_PixelMapToType(i_image, map);
	res = TWWWPixelMap_InitializePixelMap(out_pixmap, to_type, map->fWidth, map->fHeight, map);

	TWWWImage_UnlockPixelMap(in_image, i_image->fCurFrame);
	TWWWImage_Unlock(in_image);
	return res;
}

static slim_bool
TSMILPageMaker_TransOutImagePrepareForeground(TSMILPageMaker *self, TWWWPixelMap *out_pixmap, TWWWImage in_image)
{
	return TPageDepot_DuplicatePixelMapFromWWWImage(TSMILPageMaker_PageDepot(self), out_pixmap, in_image);
}

static void
TWWWPixelMap_CopyAllToDifferentType(TWWWPixelMap *self, TWWWPixelMap *out_pixmap)
{
	if (out_pixmap->fPixelMapType != SLIM_WWWPIXMAP_ARGB32 && out_pixmap->fPixelMapType != SLIM_WWWPIXMAP_ARGB16 && out_pixmap->fPixelMapType != SLIM_WWWPIXMAP_RGAB16) {
		SLIM_ASSERT_MSG(slim_false, "unsupported color type");
		return;
	}

	if (self->fPixelMapType == out_pixmap->fPixelMapType) {
		TWWWPixelMap_CopyAllToSameType(self, out_pixmap);
		return;
	}

	switch (self->fPixelMapType) {
	case SLIM_WWWPIXMAP_RGB32:
		SLIM_ASSERT(out_pixmap->fPixelMapType == SLIM_WWWPIXMAP_ARGB32);
		TWWWPixelMap_CopyAllToSameType(self, out_pixmap);
		break;
	default:
		SLIM_ASSERT_MSG(slim_false, "not supported yet");
		break;
	}
}


/* the same as TPageDepot_PageImageInitPixmap */
static slim_pix
TPageDepot_DuplicatePageImageFromWWWImage(TPageDepot *self, slim_pix in_element, slim_pix in_page_incl_pix, TWWWImage in_image)
{
	TPageImage *page_image;
	TDummyPageImage *dummy_page_image;
	slim_pix page_image_pix;
	TWWWPixelMap *new_map, *org_map;
	iTWWWImage *i_image;

	page_image_pix = TPageDepot_NewItem(self, sizeof(TDummyPageImage));
	if (page_image_pix == slim_pix_nil)
		return slim_pix_nil;

	dummy_page_image = TPageDepot_LockItem(self, page_image_pix);
	page_image = &dummy_page_image->fBase;

	page_image->fPageImageType = SLIM_PAGEIMAGE_NORMAL;
	page_image->fPageImageFlag = SLIM_PAGEIMAGE_DUMMYIMAGE;
	page_image->fImageElement = slim_pix_nil;

	page_image->fImage = WWWImage_New(&self->fClass->fWWWImageClass);
	if(!page_image->fImage){
		TPageDepot_UnlockItem(self, page_image_pix);
		TPageDepot_RemoveItem(self, page_image_pix);
		return slim_pix_nil;
	}


	i_image = TWWWImage_Lock(in_image);
	if(i_image->fWidth <=0 || i_image->fHeight <= 0 || i_image->fCurFrame < 0){
		dummy_page_image->fPrepared = slim_false;
		TWWWImage_Unlock(in_image);
		TPageDepot_UnlockItem(self, page_image_pix);
		TPageDepot_ChainChildBefore(self, in_page_incl_pix, TPageDepot_FirstChild(self, in_page_incl_pix), page_image_pix);
		return page_image_pix;
	} else {
		/* ugh! we should use InitializePixelMap instead */
#if 0
		if(!TPageDepot_PageImageInitPixmap(self, i_image->fWidth, i_image->fHeight, page_image, TWWWImage_Type(in_image))){
#else
		if(!TPageDepot_PageImageInitPixmapTransp(self, i_image->fWidth, i_image->fHeight, page_image, TWWWImage_Type(in_image))){
#endif
			TWWWImage_Delete(page_image->fImage);
			page_image->fImage = slim_nil;
			TWWWImage_Unlock(in_image);
			TPageDepot_UnlockItem(self, page_image_pix);
			TPageDepot_RemoveItem(self, page_image_pix);
			return slim_pix_nil;
		}
		dummy_page_image->fPrepared = slim_true;

		org_map = TWWWImage_LockPixelMap(in_image, i_image->fCurFrame);
		if(org_map->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED){
			if(!TWWWImage_Optimize(page_image->fImage)){
				SLIM_ASSERT(slim_false);
				TWWWImage_UnlockPixelMap(in_image, i_image->fCurFrame);
				TWWWImage_Unlock(in_image);
				TWWWImage_Delete(page_image->fImage);
				page_image->fImage = slim_nil;
				TPageDepot_UnlockItem(self, page_image_pix);
				TPageDepot_RemoveItem(self, page_image_pix);
				return slim_pix_nil;
			}
		}

		new_map = TWWWImage_LockPixelMap(page_image->fImage, 0);
#if 0
		if(new_map->fPixelMapType != org_map->fPixelMapType){
			SLIM_ASSERT(slim_false);
			TWWWImage_UnlockPixelMap(in_image, i_image->fCurFrame);
			TWWWImage_Unlock(in_image);
			TWWWImage_UnlockPixelMap(page_image->fImage, 0);
			TWWWImage_Delete(page_image->fImage);
			page_image->fImage = slim_nil;
			TPageDepot_UnlockItem(self, page_image_pix);
			TPageDepot_RemoveItem(self, page_image_pix);
			return slim_pix_nil;
		}

		TWWWPixelMap_CopyAllToSameType(org_map , new_map);
#else
		TWWWPixelMap_CopyAllToDifferentType(org_map, new_map);
#endif
		TWWWImage_UnlockPixelMap(in_image, i_image->fCurFrame);
		TWWWImage_UnlockPixelMap(page_image->fImage, 0);
		TWWWImage_Unlock(in_image);
	
		if(!TWWWImage_Optimize(page_image->fImage)){
			TWWWImage_Delete(page_image->fImage);
			page_image->fImage = slim_nil;
			TPageDepot_UnlockItem(self, page_image_pix);
			TPageDepot_RemoveItem(self, page_image_pix);
			return slim_pix_nil;
		}
		TPageDepot_UnlockItem(self, page_image_pix);
		TPageDepot_ChainChildBefore(self, in_page_incl_pix, TPageDepot_FirstChild(self, in_page_incl_pix), page_image_pix);
		return page_image_pix;
	}
}

slim_pix
TPageDepot_NewDummyImageIncl(TPageDepot *self, slim_int in_w, slim_int in_h)
{
	slim_pix pix;
	TPageInclusion_Image *image_incl;
	pix = TPageDepot_NewItem(self, sizeof(TPageInclusion_Image));
	if(!pix)
		return slim_pix_nil;

	image_incl = TPageDepot_LocateItem(self, pix);
	slim_memset(image_incl, 0, sizeof(TPageInclusion_Image));
	image_incl->fBase.fOriginalType = SLIM_PAGEINCL_TYPE_IMAGE;
	image_incl->fBase.fInclusionType = SLIM_PAGEINCL_TYPE_IMAGE;
	image_incl->fState = SLIM_IMAGEINC_DORMANT;
	image_incl->fFlag |= SLIM_IMAGEINC_SIZEAVAIL;
	image_incl->fWidth = in_w;
	image_incl->fHeight = in_h;
	image_incl->fLogicalWidth = in_w;
	image_incl->fLogicalHeight = in_h;
	TPageDepot_UnlocateItem(self, pix);
	return pix;
}

static slim_pix
TPageDepot_NewDummyPageImageWithDump(TPageDepot *self, slim_pix in_element, slim_pix in_page_image_pix)
{
	return TPageDepot_DuplicatePageImageFromWWWImage(self, in_element, TPageDepot_ParentItem(self, in_page_image_pix), TPageDepot_PageImageToWWWImage(self, in_page_image_pix));
}


static slim_bool
TSMILPageMaker_ImageCtxDumpToDummyPageImage(TSMILPageMaker *self, slim_pix in_element_pix, slim_pix in_outline_pix, TSMILBox *in_box)
{
	slim_pix page_image_pix;
	TTransitionImageCtx *trans_img_ctx;

	page_image_pix = TPageDepot_NewDummyPageImageWithDump(TSMILPageMaker_PageDepot(self), slim_pix_nil, in_box->uImageElement.fPageImage); 
	if(!page_image_pix){
		return slim_false;
	}

	trans_img_ctx = TSMILPageMaker_LocateItem(self, in_box->uMediaElement.fTransitionCtxPix);
	trans_img_ctx->fOriginalPageImage = in_box->uImageElement.fPageImage;
	trans_img_ctx->fDummyPageImage = page_image_pix;
	TSMILPageMaker_UnlocateItem(self, in_box->uMediaElement.fTransitionCtxPix);

	in_box->uImageElement.fPageImage = page_image_pix;

	return slim_true;
}


static slim_bool
TSMILPageMaker_StartTransOutImage(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box)
{
	slim_pix transition_pix;
	TTransitionImageCtx *img_ctx;
	slim_pix editor_image_pix;
	TPageImage *orig_page_image, *dummy_page_image;
	TPageDepot *depot = TSMILPageMaker_PageDepot(self);

	transition_pix = TSMILPageMaker_SearchTransitionPix(self, in_box_pix, in_box, SLIM_TKID_SMILAT_transOut);
	SLIM_ASSERT(transition_pix);

	if(!TSMILPageMaker_PrepareTransOut(self, in_box_pix, in_box, transition_pix)){
		return slim_false;
	}

	orig_page_image = TPageDepot_LocateItem(depot, in_box->uImageElement.fPageImage);
	editor_image_pix = orig_page_image->fImageElement;
	TPageDepot_UnlocateItem(depot, in_box->uImageElement.fPageImage);

	img_ctx = TSMILPageMaker_LockItem(self, in_box->uMediaElement.fTransitionCtxPix);

	if (!TSMILPageMaker_ImageCtxDumpToDummyPageImage(self, in_box->uImageElement.fBase.fEditorElement, in_box_pix, in_box)) {
		TSMILPageMaker_UnlockItem(self, in_box->uMediaElement.fTransitionCtxPix);
		TSMILPageMaker_TransitionCtxFinalize(self, in_box_pix, in_box);
		return slim_false;
	}

	dummy_page_image = TPageDepot_LocateItem(depot, img_ctx->fDummyPageImage);
	SLIM_ASSERT(dummy_page_image->fImageElement == slim_nil);
	SLIM_ASSERT(editor_image_pix);
	dummy_page_image->fImageElement = editor_image_pix;
	TPageDepot_UnlocateItem(depot, img_ctx->fDummyPageImage);

	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_img || TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animation);

	if(!TSMILPageMaker_StartTransition(self, in_box_pix, in_box)){
		TSMILPageMaker_UnlockItem(self, in_box->uMediaElement.fTransitionCtxPix);
		TSMILPageMaker_TransitionCtxFinalize(self, in_box_pix, in_box);
		return slim_false;
	}
	TSMILPageMaker_UnlockItem(self, in_box->uMediaElement.fTransitionCtxPix);

	return slim_true;
}


static slim_bool
TSMILPageMaker_StartTransOutDefault(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	switch(TSMILBox_SMIL_TKID(in_box)){
	case SLIM_TKID_SMILEL_img:
	case SLIM_TKID_SMILEL_animation:
		return TSMILPageMaker_StartTransOutImage(self, in_pix, in_box);
		break;
	case SLIM_TKID_SMILEL_text:
	case SLIM_TKID_SMILEL_textstream:
		return TSMILPageMaker_StartTransOutText(self, in_pix, in_box);
		break;
	case SLIM_TKID_SMILEL_audio:
		return TSMILPageMaker_StartTransOutAudio(self, in_pix, in_box);
		break;
	default:
		return slim_true;
		break;
	}
}

static slim_bool
TSMILPageMaker_StartTransOut(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	return TSMILPageMaker_Class(self)->fStartTransOutProc(self, in_pix, in_box);
}


slim_bool
TSMILPageMaker_ExpireTransOutStart(TSMILPageMaker *self, slim_pix in_box_pix)
{
	TSMILBox *box = TSMILPageMaker_LockItem(self, in_box_pix);
	slim_bool res;
	slim_bool ok;

	box->uMediaElement.fTransOutTimer = slim_pix_nil;

	if (!TSMILPageMaker_IsTransitionAvailable(self, box)) {
		/* ignore */
		TSMILPageMaker_UnlockItem(self, in_box_pix);
		return slim_true;
	}

	if (TSMILBox_IsTransitioning(box)) {
		/* another transition performing, ignore transOut */
		TSMILPageMaker_UnlockItem(self, in_box_pix);
		return slim_true;
	}

	if (TSMILBox_IsImageAnimation(box)) {
		if (!TSMILPageMaker_FreezeAnimation(self, in_box_pix, box)) {
			TSMILPageMaker_UnlockItem(self, in_box_pix);
			return slim_false;
		}
	}

	ok = slim_false;
	if (TSMILBox_IsTextMedia(box)) {
		ok = box->uTextElement.fPageText != slim_pix_nil ? slim_true : slim_false;
	} else {
		ok = box->uImageElement.fEditorImageElement != slim_pix_nil ? slim_true : slim_false;
	}
	if (!ok) {
		/* ignore transOut */
		TSMILPageMaker_UnlockItem(self, in_box_pix);
		return slim_true;
	}

	res = TSMILPageMaker_StartTransOut(self, in_box_pix, box);
	TSMILPageMaker_UnlockItem(self, in_box_pix);
	return res;
}

static void
TSMILPageMaker_TransitionCtxFinalize(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	TTransitionCtx *ctx;

	ctx = TSMILPageMaker_LockItem(self, in_box->uMediaElement.fTransitionCtxPix);
	TTransitionCtx_Finalize(ctx, self);
	TSMILPageMaker_UnlockItem(self, in_box->uMediaElement.fTransitionCtxPix);
	in_box->uMediaElement.fTransitionCtxPix = slim_pix_nil;
}

void
TSMILPageMaker_FinalizeAllActiveTransitions(TSMILPageMaker *self)
{
	slim_pix pix, *p, ctx_pix;
	TTransitionCtx *ctx;
	slim_pix box_pix;
	TSMILBox *box;
	if(!self->fActiveTransitions)
		return;

	pix = TSMILPageMaker_FirstChild(self, self->fActiveTransitions);
	while(pix){
		p = TSMILPageMaker_LocateItem(self, pix);
		ctx_pix = *p;
		TSMILPageMaker_UnlocateItem(self, pix);
		ctx = TSMILPageMaker_LockItem(self, ctx_pix);
		box_pix = ctx->fOutlinePix;
		TTransitionCtx_Finalize(ctx, self);
		TSMILPageMaker_UnlockItem(self, ctx_pix);
		SLIM_ASSERT(box_pix);
		box = TSMILPageMaker_LocateItem(self, box_pix);
		box->uMediaElement.fTransitionCtxPix = slim_pix_nil;
		TSMILPageMaker_UnlocateItem(self, box_pix);
		TSMILPageMaker_RemoveItem(self, ctx_pix);
		pix = TSMILPageMaker_NextItem(self, pix);
	}
	/* TSMILPageMaker_RemoveItem(self, self->fActiveTransitions); after this function, the memnode must be finalize */
	self->fActiveTransitions = slim_pix_nil;
}

static slim_bool
TSMILPageMaker_AppendToActiveTransitions(TSMILPageMaker *self, slim_pix in_trans_pix)
{
	slim_pix pix, *p;
	TTransitionCtx *ctx;
	if(!self->fActiveTransitions){
		self->fActiveTransitions = TSMILPageMaker_NewItem(self, 1);
		if(!self->fActiveTransitions)
			return slim_false;
	}
	pix = TSMILPageMaker_NewItem(self, sizeof(slim_pix));
	if(!pix)
		return slim_false;

	p = TSMILPageMaker_LocateItem(self, pix);
	*p = in_trans_pix;
	TSMILPageMaker_UnlocateItem(self, pix);
	ctx = TSMILPageMaker_LocateItem(self, in_trans_pix);
	ctx->fActivePix = pix;
	TSMILPageMaker_UnlocateItem(self, in_trans_pix);
	TSMILPageMaker_ChainChildLast(self, self->fActiveTransitions, pix);
	return slim_true;
}

slim_bool
TSMILPageMaker_StartTransition(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_bool res;
	if(!TSMILPageMaker_AppendToActiveTransitions(self, in_box->uMediaElement.fTransitionCtxPix)){
		return slim_false;
	}
	res =  (slim_pix_nil != TSMILPageMaker_RegisterTimer(self, in_pix, in_box, 1, SLIM_SMILTIMER_TRANSITION));
	if(!res)
		TSMILPageMaker_RemoveFromActiveTransitions(self, in_box->uMediaElement.fTransitionCtxPix);

	return res;
}


/*
I wanna just write 
#define TSMILPageMaker_PeekCtxDur(self, ctx) (TSMILPageMaker_PeekInt((self), (ctx)->fTransitionPix, SLIM_OFFSETOF(TTransition, fDur)))  
*/
static slim_int
TSMILPageMaker_PeekCtxDur(TSMILPageMaker *self, TTransitionCtx *in_ctx)
{
	slim_int dur;
	TTransition *trans = TSMILPageMaker_LocateItem(self, in_ctx->fTransitionPix);
	dur = trans->fDur;
	TSMILPageMaker_UnlocateItem(self, in_ctx->fTransitionPix);
	return dur;
}


static TColor
TSMILPageMaker_TransitionFadeColor(TSMILPageMaker *self, TSMILBox *in_box)
{
	slim_char *contstr;
	TColor color;
	slim_int off, len;

	contstr = TSMILPageMaker_LocateContentString(self, 0);
	if(!TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_fadeColor, &off, &len)){
		TSMILPageMaker_UnlocateContentString(self);
		return SLIM_COLOR_BLACK;
	}
	if (!slim_www_read_css_color(contstr + off, len, &color)) {
		TSMILPageMaker_UnlocateContentString(self);
		return SLIM_COLOR_BLACK;
	}
	TSMILPageMaker_UnlocateContentString(self);

	return color;
}


static slim_int
TSMILPageMaker_GetTransitionSubtype(TSMILPageMaker *self, TSMILBox *in_box, slim_int in_type)
{
	slim_char *contstr;
	slim_int subtype;
	slim_int subtype_off, subtype_len;
	slim_bool ok;

	ok = TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_subtype, &subtype_off, &subtype_len);
	if (!ok) {
		subtype_off = 0;
		subtype_len = 0;
	}

	contstr = TSMILPageMaker_LocateContentString(self, 0);
	switch (in_type) {
	case SLIM_E_SMIL_TRANSITION_BARWIPE:
		if (slim_ss_streq_ss(SLIM_T("leftToRight"), 11, contstr + subtype_off, subtype_len)) {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_LEFT_TO_RIGHT;
		} else if (slim_ss_streq_ss(SLIM_T("topToBottom"), 11, contstr + subtype_off, subtype_len)) {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_TO_BOTTOM;
		} else {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_LEFT_TO_RIGHT;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_BOXWIPE:
		if (slim_ss_streq_ss(SLIM_T("topLeft"), 7, contstr + subtype_off, subtype_len)) {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT;
		} else if (slim_ss_streq_ss(SLIM_T("topRight"), 8, contstr + subtype_off, subtype_len)) {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_RIGHT;
		} else if (slim_ss_streq_ss(SLIM_T("bottomRight"), 11, contstr + subtype_off, subtype_len)) {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_BOTTOM_RIGHT;
		} else if (slim_ss_streq_ss(SLIM_T("bottomLeft"), 10, contstr + subtype_off, subtype_len)) {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_BOTTOM_LEFT;
		} else {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_IRISWIPE:
		subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_RECTANGLE;
		break;
	case SLIM_E_SMIL_TRANSITION_ELLIPSEWIPE:
		subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_CIRCLE;
		break;
	case SLIM_E_SMIL_TRANSITION_SNAKEWIPE:
		if (slim_ss_streq_ss(SLIM_T("topLeftHorizontal"), 17, contstr + subtype_off, subtype_len)) {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT_HORIZONTAL;
		} else if (slim_ss_streq_ss(SLIM_T("topLeftVertical"), 15, contstr + subtype_off, subtype_len)) {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT_VERTICAL;
		} else {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT_HORIZONTAL;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_CLOCKWIPE:
		subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_CLOCK_WISE_TWELVE;
		break;
	case SLIM_E_SMIL_TRANSITION_PUSHWIPE:
		subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_LEFT;
		break;
	case SLIM_E_SMIL_TRANSITION_SLIDEWIPE:
		if (slim_ss_streq_ss(SLIM_T("fromLeft"), 8, contstr + subtype_off, subtype_len)) {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_LEFT;
		} else if (slim_ss_streq_ss(SLIM_T("fromTop"), 7, contstr + subtype_off, subtype_len)) {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_TOP;
		} else if (slim_ss_streq_ss(SLIM_T("fromRight"), 9, contstr + subtype_off, subtype_len)) {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_RIGHT;
		} else if (slim_ss_streq_ss(SLIM_T("fromBottom"), 10, contstr + subtype_off, subtype_len)) {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_BOTTOM;
		} else {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_LEFT;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_FADE:
		if (slim_ss_streq_ss(SLIM_T("crossfade"), 9, contstr + subtype_off, subtype_len)) {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_CROSS_FADE;
		} else if (slim_ss_streq_ss(SLIM_T("fadeFromColor"), 13, contstr + subtype_off, subtype_len)) {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_FADE_FROM_COLOR;
		} else if (slim_ss_streq_ss(SLIM_T("fadeToColor"), 11, contstr + subtype_off, subtype_len)) {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_FADE_TO_COLOR;
		} else {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_CROSS_FADE;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_AUDIOFADE:
		if (slim_ss_streq_ss(SLIM_T("fade"), 4, contstr + subtype_off, subtype_len)) {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_FADE;
		} else {
			subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_FADE;
		}
		break;
	default:
		SLIM_ASSERT_MSG(slim_false, "never reached here");
		subtype = SLIM_E_SMIL_TRANSITION_SUBTYPE_UNKNOWN;
		break;
	}

	TSMILPageMaker_UnlocateContentString(self);
	return subtype;
}


static slim_int
TSMILPageMaker_GetTransitionDur(TSMILPageMaker *self, TSMILBox *in_box)
{
	slim_char *contstr;
	slim_int dur;
	slim_int dur_off, dur_len;
	slim_int value;

	if (TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_dur, &dur_off, &dur_len)) {
		contstr = TSMILPageMaker_LocateContentString(self, 0);
		if (!slim_ss_clock_value(contstr + dur_off, dur_len, &value)) {
			TSMILPageMaker_UnlocateContentString(self);
			return 1000;
		}
		if (value > 0)
			dur = value;
		else
			dur = 1000;
		TSMILPageMaker_UnlocateContentString(self);
	} else {
		dur = 1000;
	}

	return dur;
}

static slim_int
TSMILPageMaker_GetTransitionType(TSMILPageMaker *self, TSMILBox *in_box)
{
	slim_int type;
	slim_int type_off, type_len;
	slim_char *contstr;

	if (!TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_type, &type_off, &type_len)) {
		return slim_false;
	}

	contstr = TSMILPageMaker_LocateContentString(self, 0);
	if (slim_ss_streq_ss(SLIM_T("barWipe"), 7, contstr + type_off, type_len)) {
		type = SLIM_E_SMIL_TRANSITION_BARWIPE;
	} else if (slim_ss_streq_ss(SLIM_T("boxWipe"), 7, contstr + type_off, type_len)) {
		type = SLIM_E_SMIL_TRANSITION_BOXWIPE;
	} else if (slim_ss_streq_ss(SLIM_T("irisWipe"), 8, contstr + type_off, type_len)) {
		type = SLIM_E_SMIL_TRANSITION_IRISWIPE;
	} else if (slim_ss_streq_ss(SLIM_T("ellipseWipe"), 11, contstr + type_off, type_len)) {
		type = SLIM_E_SMIL_TRANSITION_ELLIPSEWIPE;
	} else if (slim_ss_streq_ss(SLIM_T("snakeWipe"), 9, contstr + type_off, type_len)) {
		type = SLIM_E_SMIL_TRANSITION_SNAKEWIPE;
	} else if (slim_ss_streq_ss(SLIM_T("clockWipe"), 9, contstr + type_off, type_len)) {
		type = SLIM_E_SMIL_TRANSITION_CLOCKWIPE;
	} else if (slim_ss_streq_ss(SLIM_T("pushWipe"), 8, contstr + type_off, type_len)) {
		type = SLIM_E_SMIL_TRANSITION_PUSHWIPE;
	} else if (slim_ss_streq_ss(SLIM_T("slideWipe"), 9, contstr + type_off, type_len)) {
		type = SLIM_E_SMIL_TRANSITION_SLIDEWIPE;
	} else if (slim_ss_streq_ss(SLIM_T("fade"), 4, contstr + type_off, type_len)) {
		type = SLIM_E_SMIL_TRANSITION_FADE;
	} else if (slim_ss_streq_ss(SLIM_T("audioFade"), 9, contstr + type_off, type_len)) {
		type = SLIM_E_SMIL_TRANSITION_AUDIOFADE;
	} else {
		type = SLIM_E_SMIL_TRANSITION_UNKNOWN;
	}
	TSMILPageMaker_UnlocateContentString(self);

	return type;
}


static slim_bool
TSMILPageMaker_SetTransition(TSMILPageMaker *self, TSMILBox *in_box, TTransition *out_trans)
{
	slim_int type_off, type_len;

	if (!TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_type, &type_off, &type_len)) {
		return slim_false;
	}

	out_trans->fType = TSMILPageMaker_GetTransitionType(self, in_box);
	if (out_trans->fType == SLIM_E_SMIL_TRANSITION_UNKNOWN) {
		return slim_false;
	}
	out_trans->fDur = TSMILPageMaker_GetTransitionDur(self, in_box);
	out_trans->fSubType = TSMILPageMaker_GetTransitionSubtype(self, in_box, out_trans->fType);
	out_trans->fFadeColor = TSMILPageMaker_TransitionFadeColor(self, in_box);

	return slim_true;
}


static slim_pix
TPageDepot_NewTransDummyX(TPageDepot *self, slim_pix in_element, slim_int in_width, slim_int in_height, slim_int in_type)
{
	TPageImage *page_image;
	TDummyPageImage *dummy_page_image;
	slim_pix page_image_pix;


	page_image_pix = TPageDepot_NewItem(self, sizeof(TDummyPageImage));
	if (page_image_pix == slim_pix_nil)
		return slim_pix_nil;

	dummy_page_image = TPageDepot_LockItem(self, page_image_pix);
	page_image = &dummy_page_image->fBase;

	page_image->fPageImageType = SLIM_PAGEIMAGE_NORMAL;
	page_image->fPageImageFlag = SLIM_FLAG_NONE;
	page_image->fImageElement = slim_pix_nil;

	page_image->fImage = WWWImage_New(&self->fClass->fWWWImageClass);
	if(!page_image->fImage){
		TPageDepot_UnlockItem(self, page_image_pix);
		TPageDepot_RemoveItem(self, page_image_pix);
		return slim_pix_nil;
	}

	if(in_width <=0 || in_height <= 0){
		dummy_page_image->fPrepared = slim_false;
	}else {
		if(!TPageDepot_PageImageInitPixmapTransp(self, in_width, in_height, page_image, in_type)){
			TWWWImage_Delete(page_image->fImage);
			page_image->fImage = slim_nil;
			TPageDepot_UnlockItem(self, page_image_pix);
			TPageDepot_RemoveItem(self, page_image_pix);
			return slim_pix_nil;
		}
		dummy_page_image->fPrepared = slim_true;
	}

	TPageDepot_UnlockItem(self, page_image_pix);

	return page_image_pix;
}

static slim_int
TWWWImage_Type(TWWWImage in_image)
{
	TWWWPixelMap *map;
	slim_int cur_frame;
	iTWWWImage *i_img;
	slim_int type;

	i_img = TWWWImage_Locate(in_image);
	cur_frame = i_img->fCurFrame;
	TWWWImage_Unlocate(in_image);
	if(cur_frame == -1)
		return -1;
	map = TWWWImage_LockPixelMap(in_image, cur_frame);

	type = map->fPixelMapType;

	TWWWImage_UnlockPixelMap(in_image, cur_frame);

	return type;
}


static slim_pix
TPageDepot_NewTransDummyFromWWWImage(TPageDepot *self, slim_pix in_element, TWWWImage in_image)
{
	slim_int type = TWWWImage_Type(in_image);
	if(type < 0){
		return TPageDepot_NewTransDummyX(self, in_element, -1, -1, type);
	}else {
		return TPageDepot_NewTransDummyX(self, in_element, TWWWImage_Width(in_image), TWWWImage_Height(in_image),
					    type);
	}
}

static slim_pix
TPageDepot_NewTransDummyPageImage(TPageDepot *self, slim_pix in_element, slim_pix in_page_image_pix)
{
	return TPageDepot_NewTransDummyFromWWWImage(self, in_element, TPageDepot_PageImageToWWWImage(self, in_page_image_pix));
}


static slim_bool
TSMILPageMaker_ImageCtxNewDummyPageImage(TSMILPageMaker *self, slim_pix in_element_pix, slim_pix in_outline_pix, TSMILBox *in_box)
{
	slim_pix page_image_pix;
	TTransitionImageCtx *trans_img_ctx;

	TPageDepot *depot;
	slim_pix incl_pix;
	slim_pix dummy_incl_pix;
	TPageInclusion_Image *incl;

	depot = TSMILPageMaker_PageDepot(self);

	incl_pix = TPageDepot_ParentItem(depot, in_box->uImageElement.fPageImage);
	if (!incl_pix) {
		return slim_false;
	}
	incl = TPageDepot_LockItem(depot, incl_pix);
	dummy_incl_pix = TPageDepot_NewDummyImageIncl(depot, incl->fWidth, incl->fHeight);
	TPageDepot_UnlockItem(depot, incl_pix);
	if (!dummy_incl_pix) {
		return slim_false;
	}

	page_image_pix = TPageDepot_NewTransDummyPageImage(TSMILPageMaker_PageDepot(self), slim_pix_nil, in_box->uImageElement.fPageImage); 
	if(!page_image_pix){
		TPageDepot_TidyInclusionPix(depot, dummy_incl_pix);
		TPageDepot_RemoveItem(depot, dummy_incl_pix);
		return slim_false;
	}

	TPageDepot_ChainChildLast(depot, dummy_incl_pix, page_image_pix);

	trans_img_ctx = TSMILPageMaker_LocateItem(self, in_box->uMediaElement.fTransitionCtxPix);
	trans_img_ctx->fOriginalPageImage = in_box->uImageElement.fPageImage;
	trans_img_ctx->fDummyPageImage = page_image_pix;
	TSMILPageMaker_UnlocateItem(self, in_box->uMediaElement.fTransitionCtxPix);

	in_box->uImageElement.fPageImage = page_image_pix;

	return slim_true;
}




slim_bool
TSMILPageMaker_InitTransition(TSMILPageMaker *self, TSMILBox *in_box, slim_pix in_pix)
{
	TTransition *trans;

	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_transition);
	in_box->uTransitionElement.fTransitionPix = TSMILPageMaker_NewItem(self, sizeof(TTransition));
	if(slim_pix_nil == in_box->uTransitionElement.fTransitionPix)
		return slim_false;

	trans = TSMILPageMaker_LockItem(self, in_box->uTransitionElement.fTransitionPix);
	if (!TSMILPageMaker_SetTransition(self, in_box, trans)) {
		TSMILPageMaker_UnlockItem(self, in_box->uTransitionElement.fTransitionPix);
		return slim_false;
	}
	TSMILPageMaker_UnlockItem(self, in_box->uTransitionElement.fTransitionPix);

	return slim_true;
}

static void
TSMILPageMaker_TransitionPeekTypeSubType(TSMILPageMaker *self, slim_pix in_trans_pix, slim_int *out_type, slim_int *out_subtype)
{
	TTransition *trans = TSMILPageMaker_LocateItem(self, in_trans_pix);
	*out_type = trans->fType;
	*out_subtype = trans->fSubType;
	TSMILPageMaker_UnlocateItem(self, in_trans_pix);
}

void
TSMILPageMaker_PeekTypeSubType(TSMILPageMaker *self, TTransitionCtx *in_ctx, slim_int *out_type, slim_int *out_subtype)
{
	TSMILPageMaker_TransitionPeekTypeSubType(self, in_ctx->fTransitionPix, out_type, out_subtype);
}

void
TSMILPageMaker_PeekFadeColor(TSMILPageMaker *self, TTransitionCtx *in_ctx, TColor *out_fadeColor)
{
	TTransition *trans = TSMILPageMaker_LocateItem(self, in_ctx->fTransitionPix);
	*out_fadeColor = trans->fFadeColor;
	TSMILPageMaker_UnlocateItem(self, in_ctx->fTransitionPix);
}


void
TPageEditor_MediaBoxGetRect(TPageEditor *self, slim_pix in_pix, TRect *out_r)
{
	TEditorItem_Paragraph *para;
	TEditorItem_Block *editor_block;
	TEditorItem_Element *element;
	slim_pix block_pix;
	slim_pix para_pix;

	if(!in_pix){
		TRect_SetXYWH(out_r, 0, 0, 0, 0);
		return;
	}

	para_pix = TPageEditor_ParaFromElement(self, in_pix);
	SLIM_ASSERT(para_pix);
	para = TPageEditor_LocateItem(self, para_pix);
	*out_r = para->fRect;
	TPageEditor_UnlocateItem(self, para_pix);

	element = TPageEditor_LocateItem(self, in_pix);
	block_pix = element->fBox;
	TPageEditor_UnlocateItem(self, in_pix);

	editor_block = TPageEditor_LocateItem(self, block_pix);
	out_r->fX += editor_block->fRect.fX;
	out_r->fY += editor_block->fRect.fY;
	TPageEditor_UnlocateItem(self, block_pix);

	TPageEditor_TransCoordToDoc(self, block_pix, &out_r->fX, &out_r->fY);
	out_r->fX -= self->fPageLayout->fDisplayLeft; out_r->fY -= self->fPageLayout->fDisplayTop;
}



void
TSMILPageMaker_MediaGetRect(TSMILPageMaker *self,TSMILBox *in_box, TRect *out_r)
{
	TPageEditor_MediaBoxGetRect(TSMILPageMaker_Editor(self), in_box->uElement.fBase.fEditorElement, out_r);
}


static slim_int
TTransitionImageCtx_TransitionOneCommon(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent, TransitionOneCoreProc in_proc)
{
	TRect view_rect;
	TWWWImage image;
	TWWWPixelMap *editor_pix_map;
	iTWWWImage *i_image;
	TTransitionImageCtx *img_ctx = (TTransitionImageCtx*)self;
	slim_int type, subtype;
	TColor fadeColor;
	TTransitionUpdateRegion update_region;

	if(!in_box->uImageElement.fBase.fEditorElement){
		SLIM_DP(("deb0, %d", in_pix));
		return SLIM_E_OK;
	}
	image = TSMILPageMaker_BoxToWWWImage(in_maker, in_pix, in_box);
	if(!image){
		SLIM_ASSERT_MSG(slim_false, "what's going on?");
		return SLIM_E_OK;
	}
	if(self->fPrevPercent == 0){
		if(!TWWWImage_Optimize(image))
			return SLIM_E_GENERIC;
	}


	i_image = TWWWImage_Lock(image);
	editor_pix_map = TWWWImage_LockPixelMap(image, i_image->fCurFrame);

	TSMILPageMaker_PeekTypeSubType(in_maker, &img_ctx->fBase, &type, &subtype);
	TSMILPageMaker_PeekFadeColor(in_maker, &img_ctx->fBase, &fadeColor);

#ifdef SLIM_CONFIG_SMIL_USE_COPYAREA
	if (type == SLIM_E_SMIL_TRANSITION_PUSHWIPE) {
		SLIM_ASSERT(subtype == SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_LEFT);
		TSMILPageMaker_GetMediaViewRect(in_maker, in_pix, in_box, &view_rect);
		TSMILPageMaker_PushWipe_Area(in_maker, &view_rect, img_ctx->fBase.fPrevPercent, in_cur_percent);
	}
#endif

	update_region.fNumRects = 0;
	in_proc(fadeColor, &img_ctx->fForeground, &img_ctx->fBase.fBackground, editor_pix_map,  img_ctx->fBase.fPrevPercent, in_cur_percent, &update_region);

	TWWWImage_UnlockPixelMap(image, i_image->fCurFrame);
	TWWWImage_Unlock(image);

#ifdef SLIM_CONFIG_SMIL_OPTIMIZE_INVAL_RECT
	{
		slim_int i;
		TRect inval_rect;

		if (update_region.fNumRects == 0) {
			return SLIM_E_OK;
		}
		TSMILPageMaker_GetMediaViewRect(in_maker, in_pix, in_box, &view_rect);
		TTransitionUpdateRegion_Adjust(&update_region, TWWWImage_Width(image), TWWWImage_Height(image), &view_rect);

		for (i = 0; i < update_region.fNumRects; i++) {
			TRect_SetRect(&inval_rect, &update_region.fRect[i]);
			TBrowserPane_AWSInvalRect(TSMILPageMaker_Pane(in_maker), &inval_rect);
		}
	}
#else
	TSMILPageMaker_MediaGetRect(in_maker, in_box, &view_rect);
	TBrowserPane_AWSInvalRect(TSMILPageMaker_Pane(in_maker), &view_rect);
#endif

	return SLIM_E_OK;
}

static slim_int
TTransitionImageCtx_NullTransition(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_pecent)
{
	SLIM_DP(("unsupport"));
	return SLIM_E_GENERIC;
}

static slim_int
TTransitionImageCtx_TransitionOneBarWipeLeftToRight(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	return TTransitionImageCtx_TransitionOneCommon(self, in_maker, in_pix, in_box, in_cur_percent, TransitionBarWipeLeftToRight);
}

static slim_int
TTransitionImageCtx_TransitionOneBarWipeTopToBottom(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	return TTransitionImageCtx_TransitionOneCommon(self, in_maker, in_pix, in_box, in_cur_percent, TransitionBarWipeTopToBottom);
}

static slim_int
TTransitionImageCtx_TransitionOneBoxWipeTopLeft(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	return TTransitionImageCtx_TransitionOneCommon(self, in_maker, in_pix, in_box, in_cur_percent, TransitionBoxWipeTopLeft);
}

static slim_int
TTransitionImageCtx_TransitionOneBoxWipeTopRight(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	return TTransitionImageCtx_TransitionOneCommon(self, in_maker, in_pix, in_box, in_cur_percent, TransitionBoxWipeTopRight);
}

static slim_int
TTransitionImageCtx_TransitionOneBoxWipeBottomLeft(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	return TTransitionImageCtx_TransitionOneCommon(self, in_maker, in_pix, in_box, in_cur_percent, TransitionBoxWipeBottomLeft);
}

static slim_int
TTransitionImageCtx_TransitionOneBoxWipeBottomRight(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	return TTransitionImageCtx_TransitionOneCommon(self, in_maker, in_pix, in_box, in_cur_percent, TransitionBoxWipeBottomRight);
}

static slim_int
TTransitionImageCtx_TransitionOneIrisWipeRectangle(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	return TTransitionImageCtx_TransitionOneCommon(self, in_maker, in_pix, in_box, in_cur_percent, TransitionIrisWipe_Rectangle);
}

static slim_int
TTransitionImageCtx_TransitionOneElipseWipeCircle(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	return TTransitionImageCtx_TransitionOneCommon(self, in_maker, in_pix, in_box, in_cur_percent, TransitionEllipseWipe_Circle);
}

static slim_int
TTransitionImageCtx_TransitionOneSnakeWipeTopLeftHorizontal(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	return TTransitionImageCtx_TransitionOneCommon(self, in_maker, in_pix, in_box, in_cur_percent, TransitionSnakeWipe_TopLeftHorizontal);
}

static slim_int
TTransitionImageCtx_TransitionOneSnakeWipeTopLeftVertical(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	return TTransitionImageCtx_TransitionOneCommon(self, in_maker, in_pix, in_box, in_cur_percent, TransitionSnakeWipe_TopLeftVertical);
}

static slim_int
TTransitionImageCtx_TransitionOneClockWipeClockWiseTwelve(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	return TTransitionImageCtx_TransitionOneCommon(self, in_maker, in_pix, in_box, in_cur_percent, TransitionClockWipe_ClockWiseTwelve);
}

static slim_int
TTransitionImageCtx_TransitionOneSlideWipeFromLeft(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	return TTransitionImageCtx_TransitionOneCommon(self, in_maker, in_pix, in_box, in_cur_percent, TransitionSlideWipe_FromLeft);
}

static slim_int
TTransitionImageCtx_TransitionOneSlideWipeFromRight(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	return TTransitionImageCtx_TransitionOneCommon(self, in_maker, in_pix, in_box, in_cur_percent, TransitionSlideWipe_FromRight);
}

static slim_int
TTransitionImageCtx_TransitionOneSlideWipeFromTop(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	return TTransitionImageCtx_TransitionOneCommon(self, in_maker, in_pix, in_box, in_cur_percent, TransitionSlideWipe_FromTop);
}

static slim_int
TTransitionImageCtx_TransitionOneSlideWipeFromBottom(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	return TTransitionImageCtx_TransitionOneCommon(self, in_maker, in_pix, in_box, in_cur_percent, TransitionSlideWipe_FromBottom);
}

static slim_int
TTransitionImageCtx_TransitionOnePushWipeFromLeft(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	return TTransitionImageCtx_TransitionOneCommon(self, in_maker, in_pix, in_box, in_cur_percent, TransitionPushWipe_FromLeft);
}

static slim_int
TTransitionImageCtx_TransitionOneFadeCrossfade(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	return TTransitionImageCtx_TransitionOneCommon(self, in_maker, in_pix, in_box, in_cur_percent, TransitionFade_Crossfade);
}

static slim_int
TTransitionImageCtx_TransitionOneFadeFadeFromColor(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	return TTransitionImageCtx_TransitionOneCommon(self, in_maker, in_pix, in_box, in_cur_percent, TransitionFade_FadeFromColor);
}

static slim_int
TTransitionImageCtx_TransitionOneFadeFadeToColor(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	return TTransitionImageCtx_TransitionOneCommon(self, in_maker, in_pix, in_box, in_cur_percent, TransitionFade_FadeToColor);
}


static void
TransitionOneProc_FindTransIn(slim_int in_type, slim_int in_subtype, TransitionOneProc *out_proc)
{
	switch(in_type){
	case SLIM_E_SMIL_TRANSITION_BARWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_LEFT_TO_RIGHT:
			*out_proc = TTransitionImageCtx_TransitionOneBarWipeLeftToRight;
			return ;
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_TO_BOTTOM:
			*out_proc = TTransitionImageCtx_TransitionOneBarWipeTopToBottom;
			return ;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_BOXWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT:
			*out_proc = TTransitionImageCtx_TransitionOneBoxWipeTopLeft;
			return ;
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_RIGHT:
			*out_proc = TTransitionImageCtx_TransitionOneBoxWipeTopRight;
			return ;
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_BOTTOM_LEFT:
			*out_proc = TTransitionImageCtx_TransitionOneBoxWipeBottomLeft;
			return ;
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_BOTTOM_RIGHT:
			*out_proc = TTransitionImageCtx_TransitionOneBoxWipeBottomRight;
			return ;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_IRISWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_RECTANGLE:
			*out_proc = TTransitionImageCtx_TransitionOneIrisWipeRectangle;
			return ;
			break;
		default:
			SLIM_ASSERT(slim_false);
		}
		break;
	case SLIM_E_SMIL_TRANSITION_ELLIPSEWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_CIRCLE:
			*out_proc = TTransitionImageCtx_TransitionOneElipseWipeCircle;
			return ;
			break;
		default:
			SLIM_ASSERT(slim_false);
		}
		break;
	case SLIM_E_SMIL_TRANSITION_SNAKEWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT_HORIZONTAL:
			*out_proc = TTransitionImageCtx_TransitionOneSnakeWipeTopLeftHorizontal;
			return ;
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT_VERTICAL:
			*out_proc = TTransitionImageCtx_TransitionOneSnakeWipeTopLeftVertical;
			return ;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_CLOCKWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_CLOCK_WISE_TWELVE:
			*out_proc = TTransitionImageCtx_TransitionOneClockWipeClockWiseTwelve;
			return ;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_SLIDEWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_LEFT:
			*out_proc = TTransitionImageCtx_TransitionOneSlideWipeFromLeft;
			return ;
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_RIGHT:
			*out_proc = TTransitionImageCtx_TransitionOneSlideWipeFromRight;
			return ;
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_TOP:
			*out_proc = TTransitionImageCtx_TransitionOneSlideWipeFromTop;
			return ;
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_BOTTOM:
			*out_proc = TTransitionImageCtx_TransitionOneSlideWipeFromBottom;
			return ;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_PUSHWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_LEFT:
			*out_proc = TTransitionImageCtx_TransitionOnePushWipeFromLeft;
			return ;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_FADE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_CROSS_FADE:
			*out_proc = TTransitionImageCtx_TransitionOneFadeCrossfade;
			return ;
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FADE_FROM_COLOR:
			*out_proc = TTransitionImageCtx_TransitionOneFadeFadeFromColor;
			return ;
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FADE_TO_COLOR:
			*out_proc = TTransitionImageCtx_TransitionOneFadeFadeToColor;
			return ;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	default:
		*out_proc = TTransitionImageCtx_NullTransition;
		break;
	}
}


static void
TransitionOneProc_FindTransOut(slim_int in_type, slim_int in_subtype, TransitionOneProc *out_proc)
{
	switch(in_type){
	case SLIM_E_SMIL_TRANSITION_BARWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_LEFT_TO_RIGHT:
			*out_proc = TTransOutImageCtx_TransOutOne;
			return ;
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_TO_BOTTOM:
			*out_proc = TTransitionImageCtx_TransitionOneBarWipeTopToBottom;
			*out_proc = TTransOutImageCtx_TransOutOne;
			return ;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_BOXWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT:
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_RIGHT:
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_BOTTOM_RIGHT:
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_BOTTOM_LEFT:
			*out_proc = TTransitionImageCtx_TransitionOneBoxWipeTopLeft;
			*out_proc = TTransOutImageCtx_TransOutOne;
			return ;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_IRISWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_RECTANGLE:
			*out_proc = TTransitionImageCtx_TransitionOneIrisWipeRectangle;
			*out_proc = TTransOutImageCtx_TransOutOne;
			return ;
			break;
		default:
			SLIM_ASSERT(slim_false);
		}
		break;
	case SLIM_E_SMIL_TRANSITION_ELLIPSEWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_CIRCLE:
			*out_proc = TTransitionImageCtx_TransitionOneElipseWipeCircle;
			*out_proc = TTransOutImageCtx_TransOutOne;
			return ;
			break;
		default:
			SLIM_ASSERT(slim_false);
		}
		break;
	case SLIM_E_SMIL_TRANSITION_SNAKEWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT_HORIZONTAL:
			*out_proc = TTransitionImageCtx_TransitionOneSnakeWipeTopLeftHorizontal;
			*out_proc = TTransOutImageCtx_TransOutOne;
			return ;
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT_VERTICAL:
			*out_proc = TTransitionImageCtx_TransitionOneSnakeWipeTopLeftVertical;
			*out_proc = TTransOutImageCtx_TransOutOne;
			return ;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_CLOCKWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_CLOCK_WISE_TWELVE:
			*out_proc = TTransitionImageCtx_TransitionOneClockWipeClockWiseTwelve;
			*out_proc = TTransOutImageCtx_TransOutOne;
			return ;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_SLIDEWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_LEFT:
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_RIGHT:
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_TOP:
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_BOTTOM:
			*out_proc = TTransitionImageCtx_TransitionOneSlideWipeFromLeft;
			*out_proc = TTransOutImageCtx_TransOutOne;
			return ;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_PUSHWIPE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_LEFT:
			*out_proc = TTransitionImageCtx_TransitionOnePushWipeFromLeft;
			*out_proc = TTransOutImageCtx_TransOutOne;
			return ;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_E_SMIL_TRANSITION_FADE:
		switch (in_subtype) {
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_CROSS_FADE:
			*out_proc = TTransitionImageCtx_TransitionOneFadeCrossfade;
			*out_proc = TTransOutImageCtx_TransOutOne;
			return ;
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FADE_FROM_COLOR:
			*out_proc = TTransitionImageCtx_TransitionOneFadeFadeFromColor;
			*out_proc = TTransOutImageCtx_TransOutOne;
			return ;
			break;
		case SLIM_E_SMIL_TRANSITION_SUBTYPE_FADE_TO_COLOR:
			*out_proc = TTransitionImageCtx_TransitionOneFadeFadeToColor;
			*out_proc = TTransOutImageCtx_TransOutOne;
			return ;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	*out_proc = TTransitionImageCtx_NullTransition;
}

static void
TransitionOneProc_Find(slim_int in_type, slim_int in_subtype, TransitionOneProc *out_proc, slim_bool in_transinp)
{
	if(in_transinp){
		TransitionOneProc_FindTransIn(in_type, in_subtype, out_proc);
	}else {
		TransitionOneProc_FindTransOut(in_type, in_subtype, out_proc);
	}
}


slim_bool
TSMILPageMaker_PrepareTransition(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_pix in_trans_pix)
{
	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_img || TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animation);
	SLIM_ASSERT(!in_box->uMediaElement.fTransitionCtxPix); 
	in_box->uMediaElement.fTransitionCtxPix = TransitionCtx_New(self, in_pix, in_box, in_trans_pix);
	return (slim_pix_nil != in_box->uMediaElement.fTransitionCtxPix);
}



static slim_int
TSMILPageMaker_TransitionOne(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TTransitionCtx *in_ctx, slim_int in_cur_percent)
{
	if(!TSMILBox_StateActive(in_box))
		return SLIM_E_GENERIC;
	return in_ctx->fTransitionOneProc(in_ctx, self, in_pix, in_box, in_cur_percent);
}

static slim_int
TSMILPageMaker_Transition(TSMILPageMaker *self, slim_pix in_pix, TTransitionCtx *in_ctx)
{
	slim_int now;
	slim_int cur_percent;
	slim_int dur, err;
	TSMILBox *box;

	if(in_ctx->fFirstTime){
		in_ctx->fStartTick = TSMILPageMaker_GetDocTickCount(self);
		in_ctx->fFirstTime = slim_false;
	}

	now = TSMILPageMaker_GetDocTickCount(self);
	dur = TSMILPageMaker_PeekCtxDur(self, in_ctx);
	dur -= (in_ctx->fStartTick - in_ctx->fBaseTick);

	box = TSMILPageMaker_LocateItem(self, in_pix);
	if (TSMILBox_GetDisplayDuration(box, self) < dur) {
		TSMILPageMaker_UnlocateItem(self, in_pix);
		return SLIM_POLL_DONE;
	}
	TSMILPageMaker_UnlocateItem(self, in_pix);

	if(dur <= 0){
		return SLIM_POLL_DONE;
	}else {
		cur_percent = ((now - in_ctx->fStartTick)*100) / dur;
	}

	if (cur_percent == in_ctx->fPrevPercent) {
		return SLIM_POLL_CONTINUE;
	}

	if(cur_percent > 100)
		cur_percent = 100;

	box = TSMILPageMaker_LockItem(self, in_pix);
	err = TSMILPageMaker_TransitionOne(self, in_pix, box, in_ctx, cur_percent);
	TSMILPageMaker_UnlockItem(self, in_pix);
	in_ctx->fPrevPercent = cur_percent;

	if(err != SLIM_E_OK){
		cur_percent = 100;
		return SLIM_POLL_DONE;
	}

	if(cur_percent == 100)
		return SLIM_POLL_DONE;

	return SLIM_POLL_CONTINUE;
}

static slim_bool
TSMILPageMaker_TransitionImageCtxEditorImageReady(TSMILPageMaker *self, TTransitionImageCtx *in_ctx, TSMILBox *in_box)
{
	TPageDepot *depot;
	TDummyPageImage *dummy_page_image;
	slim_bool res;

	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_img || TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animation);

	depot = TSMILPageMaker_PageDepot(self);
	dummy_page_image = TPageDepot_LocateItem(depot, in_ctx->fDummyPageImage);
	res = dummy_page_image->fPrepared;
	TPageDepot_UnlocateItem(depot, in_ctx->fDummyPageImage);

	return res;
}


#if 0
static slim_bool
TPageDepot_PageImageInitPixmap(TPageDepot *self, slim_int in_width, slim_int in_height, TPageImage *out_page_image, slim_int in_type)
{
	slim_int src_type;
	TWWWPixelMap *map;
	TRect r;

	
	SLIM_ASSERT((in_width > 0) && (in_height > 0) && (in_type >= 0));
	if(in_width <=0 || in_height <= 0 || in_type < 0){
		return slim_false;
	}

	switch(in_type){
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_RGB16:
		src_type = SLIM_WWWIMAGE_SRC_RGB32;
		break;
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
		src_type = SLIM_WWWIMAGE_SRC_ARGB32;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	if(!TWWWImage_AppendFirstFrame(out_page_image->fImage, src_type, in_width, in_height)){
		return slim_false;
	}

	map = TWWWImage_LockPixelMap(out_page_image->fImage, 0);

	r.fX = r.fY = 0;
	r.fWidth = in_width;
	r.fHeight = in_height;

	map->fValidLines = in_height;

	map->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	TWWWImage_UnlockPixelMap(out_page_image->fImage, 0);
	
	out_page_image->fAltText = slim_nil;
	out_page_image->fDocWidth = in_width; out_page_image->fDocHeight = in_height; /* ugh! may be a little diffrent */
	return slim_true;

}
#endif


static slim_bool
TPageDepot_PageImageInitPixmapTransp(TPageDepot *self, slim_int in_width, slim_int in_height, TPageImage *out_page_image, slim_int in_type)
{
	slim_int src_type;
	TWWWPixelMap *map;
	TRect r;

	
	SLIM_ASSERT((in_width > 0) && (in_height > 0) && (in_type >= 0));
	if(in_width <=0 || in_height <= 0 || in_type < 0){
		return slim_false;
	}

	switch(in_type){
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGAB16:
		src_type = SLIM_WWWIMAGE_SRC_ARGB32;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	if(!TWWWImage_AppendFirstFrame(out_page_image->fImage, src_type, in_width, in_height)){
		return slim_false;
	}

	map = TWWWImage_LockPixelMap(out_page_image->fImage, 0);

	r.fX = r.fY = 0;
	r.fWidth = in_width;
	r.fHeight = in_height;

	TWWWPixelMap_FillRectTransp(map, &r);
	map->fValidLines = in_height;

	map->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	TWWWImage_UnlockPixelMap(out_page_image->fImage, 0);
	
	out_page_image->fAltText = slim_nil;
	out_page_image->fDocWidth = in_width; out_page_image->fDocHeight = in_height; /* ugh! may be a little diffrent */

	return slim_true;

}



/* similar to TPageDepot_NotifyImageSizeFixed*/
static void
TPageDepot_MyNotifyImageSizeFixed(TPageDepot *self, slim_pix in_page_image_pix, TPageImage *in_page_image)
{
	slim_int dummy, y, rdx, rdy;
	slim_pix para_pix, image_box_pix;
	TPageEditor *editor;
	TEditorItem *editor_box;
	TEditorItem_Image *editor_image;

	editor = TPageDepot_PageEditor(self);
	para_pix = slim_pix_nil;
	image_box_pix = TPageDepot_PageImageBoxPix(self, in_page_image_pix);
	if (image_box_pix != slim_pix_nil){
		SLIM_ASSERT(in_page_image->fPageImageType == SLIM_PAGEIMAGE_NORMAL);
		editor_box = TPageEditor_LocateItem(editor, image_box_pix);
		editor_image = &editor_box->uImage;

		if ((editor_image->fEditorImageFlag & (SLIM_EDITOR_IMAGE_ORIG_SIZE_AVAIL|SLIM_EDITOR_IMAGE_SIZE_SPECIFIED))
			== SLIM_FLAG_NONE){
			para_pix = TPageEditor_ParentItem(editor, image_box_pix);
			y = editor_image->fRect.fY;
			TPageEditor_InlineRelativeOffsetToParagraph(editor, editor_image->fInline, &rdx, &rdy);
			y += rdy;
			dummy = 0;
			TPageEditor_TransCoordToDoc(editor, para_pix, &dummy, &y);
			TPageEditor_RequestReformatPartial(editor, para_pix, y);
		}
		TPageEditor_UnlocateItem(editor, image_box_pix);
	}
}


static slim_bool
TSMILPageMaker_PrepareDummyPage(TSMILPageMaker *self, TTransitionImageCtx *in_ctx, TSMILBox *in_box, slim_int in_width, slim_int in_height, slim_int in_type)
{
	TPageDepot *depot;
	TPageImage *page_image;
	slim_bool res;

	SLIM_ASSERT(!TSMILPageMaker_TransitionImageCtxEditorImageReady(self, in_ctx, in_box));
	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_img || TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animation);

	depot = TSMILPageMaker_PageDepot(self);

	page_image = TPageDepot_LockItem(depot, in_ctx->fDummyPageImage);
	res = TPageDepot_PageImageInitPixmapTransp(depot, in_width, in_height, page_image, in_type);

	if(res){
		res = TWWWImage_Optimize(page_image->fImage);
	}

	if(res){
		TPageDepot_MyNotifyImageSizeFixed(depot, in_ctx->fDummyPageImage, page_image);
	}

	TPageDepot_UnlockItem(depot, in_ctx->fDummyPageImage);
	
	return res;

}


/* just test code */
static slim_bool
TSMILPageMaker_PrepareForeground(TSMILPageMaker *self, TWWWImage in_image, TWWWPixelMap *out_pixmap)
{
	iTWWWImage *i_image;
	TWWWPixelMap *map;
	slim_bool res;
	slim_int to_type;
	
	i_image = TWWWImage_Lock(in_image);
	map = TWWWImage_LockCurPixelMap(in_image);


	to_type = iTWWWImage_PixelMapToType(i_image, map);
	res = TWWWPixelMap_InitializePixelMap(out_pixmap, to_type, map->fWidth, map->fHeight, map);

	TWWWImage_UnlockCurPixelMap(in_image);
	TWWWImage_Unlock(in_image);
	return res;
}


static slim_bool
TSMILPageMaker_PrepareBackgroundTransparent(TSMILPageMaker *self, TWWWPixelMap *out_pixmap, slim_int in_type, TRect *in_rect)
{
	TRect r;
	TWWWPixelMap_Initialize(out_pixmap, &TSMILPageMaker_PageDepot(self)->fClass->fWWWPixelMapClassPool);
	TWWWPixelMap_SetType(out_pixmap, in_type);
	TWWWPixelMap_SetSize(out_pixmap, in_rect->fWidth, in_rect->fHeight);
	if(!TWWWPixelMap_AllocPixels(out_pixmap)){
		TWWWPixelMap_Finalize(out_pixmap);
		return slim_false;
	}
	
	r = *in_rect;
	r.fX = r.fY = 0;
	TWWWPixelMap_FillRectTransp(out_pixmap, &r);
	return slim_true;
}

slim_bool
TSMILPageMaker_DumpScreenToPixelMap(TSMILPageMaker *self, TWWWPixelMap *out_pixmap, TRect *in_rect)
{
	TAWSPane pane = self->fBase.fPane->fAWSPane;
	if (TSMILPageMaker_Class(self)->fAWSDumpScreenToPixelMapProc) {
		return (TSMILPageMaker_Class(self)->fAWSDumpScreenToPixelMapProc)(pane, out_pixmap, in_rect);
	}
	return slim_false;
}


/* TSMILPageMaker_PrepareBackgroundTransparent */
static slim_bool
TSMILPageMaker_PrepareBackgroundWithDump(TSMILPageMaker *self, TWWWPixelMap *out_pixmap, slim_int in_type, TRect *in_rect)
{
	slim_bool res;
	TWWWPixelMap_Initialize(out_pixmap, &TSMILPageMaker_PageDepot(self)->fClass->fWWWPixelMapClassPool);
	TWWWPixelMap_SetType(out_pixmap, in_type);
	TWWWPixelMap_SetSize(out_pixmap, in_rect->fWidth, in_rect->fHeight);
	if(!TWWWPixelMap_AllocPixels(out_pixmap)){
		TWWWPixelMap_Finalize(out_pixmap);
		return slim_false;
	}
	res = TSMILPageMaker_DumpScreenToPixelMap(self, out_pixmap, in_rect);
	if(!res){
		TWWWPixelMap_Finalize(out_pixmap);
		return slim_false;
	}
	return slim_true;
}


static slim_bool
TWWWImage_IsDecoded(TWWWImage self)
{
	iTWWWImage *i_image;
	TWWWPixelMap *pixmap;
	slim_int frames;
	slim_bool res;

	i_image = TWWWImage_Lock(self);
	frames = i_image->fFrames;
	if (frames <= 0) {
		TWWWImage_Unlock(self);
		return slim_false;
	}

	pixmap = TWWWImage_LockPixelMap(self, i_image->fCurFrame);
	res = slim_false;
	if (pixmap->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED) {
		res = slim_true;
	}
	TWWWImage_UnlockPixelMap(self, i_image->fCurFrame);
	TWWWImage_Unlock(self);

	return res;
}


#ifdef SLIM_CONFIG_SMIL_USE_COPYAREA
#define TTransition_NeedDumpedBackground(type, sub_type) slim_false
#else
#define TTransition_NeedDumpedBackground(type, sub_type) \
    ((type) == SLIM_E_SMIL_TRANSITION_PUSHWIPE)
#endif


slim_bool
TSMILPageMaker_TransitionNeedDumpedBackground(TSMILPageMaker *self, slim_pix in_trans_pix)
{
	TTransition *trans;

	trans = TSMILPageMaker_LocateItem(self, in_trans_pix);
	if (TTransition_NeedDumpedBackground(trans->fType, trans->fSubType)) {
		TSMILPageMaker_UnlocateItem(self, in_trans_pix);
		return slim_true;
	}
	TSMILPageMaker_UnlocateItem(self, in_trans_pix);
	return slim_false;
}


static slim_pix
TSMILPageMaker_GetBGImagePix(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_pix bg_page_image_pix;
	slim_pix block_pix;
	TEditorStyle_BlockDisplayEx *block_ex;
	TEditorItem_Block *block;
	TPageEditor *editor = TSMILPageMaker_Editor(self);

	bg_page_image_pix = slim_pix_nil;
	block_pix = TPageEditor_ElementBoxPix(editor, in_box->uMediaElement.fBase.fEditorElement);
	block = TPageEditor_LockItem(editor, block_pix);
	if (block->fDisplayStyleEx) {
		block_ex = (TEditorStyle_BlockDisplayEx*)TEditorStyleExVarBag_LocateItem(&editor->fVarBag, block->fDisplayStyleEx);
		bg_page_image_pix = block_ex->fBackgroundImage;
		TEditorStyleExVarBag_UnlocateItem(&editor->fVarBag, block->fDisplayStyleEx);
	}
	TPageEditor_UnlockItem(editor, block_pix);

	return bg_page_image_pix;
}


slim_bool
TSMILPageMaker_HasBackgroundImage(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	return (TSMILPageMaker_GetBGImagePix(self, in_pix, in_box) ? slim_true : slim_false);
}


slim_bool
TSMILPageMaker_IsPageImageDecoded(TSMILPageMaker *self, slim_pix in_pix)
{
	TPageDepot *depot = TSMILPageMaker_PageDepot(self);
	slim_pix incl_pix;
	TPageInclusion_Image *image_incl;
	slim_bool res;

	incl_pix = TPageDepot_ParentItem(depot, in_pix);
	image_incl = TPageDepot_LocateItem(depot, incl_pix);
	if (image_incl->fImage)
		res = TWWWImage_IsDecoded(image_incl->fImage);
	else
		res = slim_false;
	TPageDepot_UnlocateItem(depot, incl_pix);

	return res;
}


slim_bool
TSMILPageMaker_IsBGImageDecoded(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_pix bg_page_image_pix;

	SLIM_ASSERT(TSMILBox_IsMedia(in_box));

	bg_page_image_pix = TSMILPageMaker_GetBGImagePix(self, in_pix, in_box);
	if (!bg_page_image_pix) {
		return slim_true;
	}

	return TSMILPageMaker_IsPageImageDecoded(self, bg_page_image_pix);
}


/* DecodeProgress */
static slim_int
TSMILPageMaker_TransitionImagePrepareProgress(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box, slim_pix in_ctx_pix, TTransitionCtx *in_ctx)
{
	TTransitionImageCtx *img_ctx;
	TWWWPixelMap *map;
	TWWWImage image;
	slim_pix incl_pix;
	TPageInclusion_Image *image_incl;
	iTWWWImage *img;
	slim_int type;
	TRect r;
	slim_int w, h;
	TWWWImageClass *img_class;
	slim_bool optimized;
	TWWWPixelMap temp;
	TPageDepot *depot;
	TSMILBox *target_box;

	img_ctx = (TTransitionImageCtx*)in_ctx;
	depot = TSMILPageMaker_PageDepot(self);

	incl_pix = TPageDepot_ParentItem(depot, img_ctx->fOriginalPageImage);
	image_incl = TPageDepot_LocateItem(depot, incl_pix);

	if (image_incl->fFlag & (SLIM_IMAGEINC_ONERROR_POSTED|SLIM_IMAGEINC_ONERROR_FIRED)) {
		TPageDepot_UnlocateItem(depot, incl_pix);
		return SLIM_POLL_ERROR;
	}
	TPageDepot_UnlocateItem(depot, incl_pix);

	if (!TPageDepot_IsImageInclusionSizeAvail(depot, img_ctx->fOriginalPageImage)) {
		return SLIM_POLL_CONTINUE;
	}

	incl_pix = TPageDepot_ParentItem(depot, img_ctx->fOriginalPageImage);
	image_incl = TPageDepot_LocateItem(depot, incl_pix);
	image = image_incl->fImage;
	TPageDepot_UnlocateItem(depot, incl_pix);

	if (!TWWWImage_IsDecoded(image)) {
		TPageDepot_StartImageDecode(depot, img_ctx->fOriginalPageImage);
		return SLIM_POLL_CONTINUE;
	}

	target_box = TSMILPageMaker_LockItem(self, img_ctx->fBase.fOutlinePix);
	if (TSMILPageMaker_TransitionNeedDumpedBackground(self, img_ctx->fBase.fTransitionPix)) {
		if (TSMILPageMaker_HasBackgroundImage(self, img_ctx->fBase.fOutlinePix, target_box)) {
			if (!TSMILPageMaker_IsBGImageDecoded(self, img_ctx->fBase.fOutlinePix, target_box)) {
				slim_pix bg_page_image_pix;
				TSMILPageMaker_UnlockItem(self, img_ctx->fBase.fOutlinePix);

				bg_page_image_pix = TSMILPageMaker_GetBGImagePix(self, img_ctx->fBase.fOutlinePix, target_box);
				if (bg_page_image_pix) {
					TPageDepot_StartImageDecode(depot, bg_page_image_pix);
				}
				return SLIM_POLL_CONTINUE;
			}
		}
	}
	TSMILPageMaker_UnlockItem(self, img_ctx->fBase.fOutlinePix);

	map = TWWWImage_LockCurPixelMap(image);
	optimized = (map->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED);
	type = map->fPixelMapType;
	w = map->fWidth;
	h = map->fHeight;
	TWWWImage_UnlockCurPixelMap(image);

	if(!TSMILPageMaker_TransitionImageCtxEditorImageReady(self, img_ctx, in_box)){
		if(!TSMILPageMaker_PrepareDummyPage(self, img_ctx, in_box, w, h, type)){
			return SLIM_POLL_ERROR;
		}
	}

	if(!TSMILPageMaker_PrepareForeground(self, image, &img_ctx->fForeground)){
		return SLIM_POLL_ERROR;
	}

	img = TWWWImage_Lock(image);
	img_class = img->fClass;
	TWWWImage_Unlock(image);

	if(!TWWWPixelMap_Optimize(&img_ctx->fForeground, img_class->fPixelMapTypeTo[img_ctx->fForeground.fPixelMapType].fNativePixelMapType)){
		TWWWPixelMap_Finalize(&img_ctx->fForeground);
		return SLIM_POLL_ERROR;
	}

	/* temporary */
	if(!optimized){
		type = img_class->fPixelMapTypeTo[type].fNativePixelMapType;
	}

	if (TSMILPageMaker_TransitionNeedDumpedBackground(self, in_ctx->fTransitionPix)) {
		TSMILPageMaker_GetMediaViewRect(self, in_box_pix, in_box, &r);
		if(!TSMILPageMaker_PrepareBackgroundWithDump(self, &temp, type, &r)){
			TWWWPixelMap_Finalize(&img_ctx->fForeground);
			return SLIM_POLL_ERROR;
		}
	} else {
		TRect_SetXYWH(&r, 0, 0, w, h);
		if (!TSMILPageMaker_PrepareBackgroundTransparent(self, &temp, type, &r)) {
			TWWWPixelMap_Finalize(&img_ctx->fForeground);
			return SLIM_POLL_ERROR;
		}
	}
	if(!TWWWPixelMap_InitializePixelMap(&img_ctx->fBase.fBackground, type, w, h, &temp)){
		TWWWPixelMap_Finalize(&img_ctx->fForeground);
		TWWWPixelMap_Finalize(&temp);
		return SLIM_POLL_ERROR;
	}
	TWWWPixelMap_Finalize(&temp);
	
	TransitionImageCtx_SetFG(img_ctx);
	TransitionImageCtx_SetBG(img_ctx);
	
	return SLIM_POLL_DONE;
}


static slim_bool
TTransitionImageCtx_Initialize(TTransitionImageCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_pix in_trans_pix)
{
	TransitionOneProc  proc;
	slim_int type, subtype;

	TSMILPageMaker_TransitionPeekTypeSubType(in_maker, in_trans_pix, &type, &subtype);
	TransitionOneProc_Find(type, subtype, &proc, slim_true);
	TTransitionCtx_BaseInitialize(&self->fBase, in_trans_pix, in_maker, SLIM_E_SMIL_TRANS_CTX_IMAGE, proc, TSMILPageMaker_TransitionImagePrepareProgress, TTransitionImageCtx_Finalize);
	self->fBase.fOutlinePix = in_pix;
	TransitionImageCtx_ClearFlag(self);

	return slim_true;
}


struct LookUpArg{
	TSMILPageMaker *fMaker;
	slim_char *fContStr;
	slim_char *fID;
	slim_int fLen;
	slim_pix fPix;
};


static slim_int
Tree_Foreach_LookUp_Transition( slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	struct LookUpArg *arg = (struct LookUpArg *)in_arg;
	slim_int off,len;
	TSMILBox *box = (TSMILBox*)in_item;

	if( !TSMILBox_IsSMILElem(box) ){
		return SLIM_TREE_FOREACH_CONTINUE;
	}

	if (TSMILBox_SMIL_TKID(box) != SLIM_TKID_SMILEL_transition) {
		return SLIM_TREE_FOREACH_CONTINUE;
	}

	if(!TSMILPageMaker_FindAttribute(arg->fMaker, box, SLIM_TKID_SMILAT_id, &off, &len)){
		return SLIM_TREE_FOREACH_CONTINUE;
	}

	if(slim_ss_streq_ss(arg->fContStr+off, len, arg->fID, arg->fLen)){
		arg->fPix = in_pix;
		return SLIM_TREE_FOREACH_BREAK;
	}

	return SLIM_TREE_FOREACH_CONTINUE;
}


static slim_pix
TSMILPageMaker_LookUpTransition(TSMILPageMaker *self, slim_char *in_contstr, slim_char *in_s, slim_int in_len)
{
	struct LookUpArg arg;
	TSMILBox *trans_box;
	slim_pix pix;
	arg.fMaker = self;
	arg.fContStr = in_contstr;
	arg.fID = in_s;
	arg.fLen = in_len;
	arg.fPix = slim_pix_nil;
	
	TPageOutline_Foreach1(TSMILPageMaker_Outline(self), slim_pix_nil,
			      Tree_Foreach_LookUp_Transition, (slim_opaque)&arg, slim_nil);

	pix = slim_pix_nil;
	if(arg.fPix){
		trans_box = TSMILPageMaker_LocateItem(self, arg.fPix);
		pix = trans_box->uTransitionElement.fTransitionPix;
		TSMILPageMaker_UnlocateItem(self, arg.fPix);
	}
	return pix;
}


slim_pix
TSMILPageMaker_SearchTransitionPix(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int in_tkid)
{
	slim_char *s;
	slim_int off, len;
	slim_pix res;

	if(!TSMILPageMaker_FindAttribute(self, in_box, in_tkid, &off, &len))
		return slim_pix_nil;

	s = TSMILPageMaker_LockContentString(self, 0);
	res =  TSMILPageMaker_LookUpTransition(self, s, s+off, len);
	TSMILPageMaker_UnlockContentString(self);
	return res;
}


void
TSMILPageMaker_StopTransOut(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	if(in_box->uMediaElement.fTransOutTimer){
		TSMILPageMaker_RemoveTimer(self, in_box->uMediaElement.fTransOutTimer);
		in_box->uMediaElement.fTransOutTimer = slim_pix_nil;
	}
	/* ctx finalize will be done by TransitionProgress */
}


static slim_bool
TSMILPageMaker_RegisterTransOutX(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int in_offset)
{
	slim_pix transition_pix;
	slim_int wait_time;
	TTransition *trans;

	SLIM_ASSERT(in_pix && in_box);
	SLIM_ASSERT(TSMILPageMaker_IsTransitionAvailable(self, in_box));

	transition_pix = TSMILPageMaker_SearchTransitionPix(self, in_pix, in_box, SLIM_TKID_SMILAT_transOut);
	if (!transition_pix)
		return slim_true;

	trans = TSMILPageMaker_LocateItem(self, transition_pix);
	wait_time = in_offset - trans->fDur;
	TSMILPageMaker_UnlocateItem(self, transition_pix);

	/*
	  ugh!
 	  According to section 5 of
	  http://www.w3.org/TR/smil20/smil-transitions.html#TransitionEffects-TransitionAttribute
	  */
	if (wait_time < 0)
		return slim_true;

	in_box->uMediaElement.fTransOutTimer = TSMILPageMaker_RegisterTimer(self, in_pix, in_box, wait_time, SLIM_SMILTIMER_TRANSOUT_START);
	if(!in_box->uMediaElement.fTransOutTimer)
		return slim_false;

	return slim_true;
}


slim_bool
TSMILPageMaker_EventTransOut(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int in_offset_sec)
{
	slim_int old_expire;
	slim_int new_expire;
	TSMILTimer *timer;
	TTransition *trans;
	slim_pix transition_pix;

	transition_pix = TSMILPageMaker_SearchTransitionPix(self, in_pix, in_box, SLIM_TKID_SMILAT_transOut);
	if(!transition_pix)
		return slim_true;

	if (TSMILBox_IsTransitioning(in_box)) {
		/* another transition performing, ignore transOut */
		return slim_true;
	}

	if (TSMILPageMaker_IsTransitionAvailable(self, in_box) && !in_box->uMediaElement.fTransOutTimer)
		return TSMILPageMaker_RegisterTransOutX(self, in_pix, in_box, in_offset_sec);
	
	timer = TSMILPageMaker_LocateItem(self, in_box->uMediaElement.fTransOutTimer);
	old_expire = timer->fBase.fExpire;
	TSMILPageMaker_UnlocateItem(self, in_box->uMediaElement.fTransOutTimer);

	new_expire = TSMILPageMaker_GetDocTickCount(self) + in_offset_sec;
	trans = TSMILPageMaker_LocateItem(self, transition_pix);
	new_expire -= trans->fDur;
	TSMILPageMaker_UnlocateItem(self, transition_pix);

	if(new_expire - old_expire > 0)
		return slim_true;

	if (TSMILPageMaker_IsTransitionAvailable(self, in_box)) {
		/* prioritize latter */
		TSMILPageMaker_RemoveTimer(self, in_box->uMediaElement.fTransOutTimer);
		in_box->uMediaElement.fTransOutTimer = slim_pix_nil;
		return TSMILPageMaker_RegisterTransOutX(self, in_pix, in_box, in_offset_sec);
	}
	return slim_true;
}


slim_bool
TSMILPageMaker_RegisterTransOut(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	return TSMILPageMaker_RegisterTransOutX(self, in_pix, in_box, TSMILBox_ActiveDur(in_box, self));
}

static slim_bool
TSMILPageMaker_AppendImageElementWithTransition(TSMILPageMaker *self, slim_pix in_element_pix, slim_pix in_outline_pix,
												TSMILBox *in_box, slim_pix in_trans_pix, slim_pix *inout_element_pix)
{
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	TElementStyle image_element_style;
	slim_pix res_pix;
	slim_bool ok;

	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_img || TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animation);
	SLIM_ASSERT(!TSMILBox_IsEmbedAnimation(in_box));

	if(!TSMILPageMaker_InitImageElementStyle(self, in_outline_pix, in_box, &image_element_style)){
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		return slim_false;
	}

	if(!TSMILPageMaker_PrepareTransition(self, in_outline_pix, in_box, in_trans_pix)){
		TElementStyle_Tidy(&image_element_style, TSMILPageMaker_ElementStyleClass(self));
		return slim_false;
	}

	if (!TSMILPageMaker_ImageCtxNewDummyPageImage(self, in_element_pix, in_outline_pix, in_box)) {
		TSMILPageMaker_TransitionCtxFinalize(self, in_outline_pix, in_box);
		editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
		ok = TPageEditor_AppendImageElement(editor, in_element_pix, &self->fBase.fBeforeThis,
			&image_element_style, in_box->uImageElement.fPageImage, inout_element_pix);
		editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
		TElementStyle_Tidy(&image_element_style, TSMILPageMaker_ElementStyleClass(self));
		return ok;
	}
	
	res_pix = *inout_element_pix;
	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
	ok = TPageEditor_AppendImageElement(editor, in_element_pix, &self->fBase.fBeforeThis,
		&image_element_style, in_box->uImageElement.fPageImage, &res_pix);
	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
	if (!ok) {
		TSMILPageMaker_TransitionCtxFinalize(self, in_outline_pix, in_box);
		TElementStyle_Tidy(&image_element_style, TSMILPageMaker_ElementStyleClass(self));
		return slim_false;
	}

	TElementStyle_Tidy(&image_element_style, TSMILPageMaker_ElementStyleClass(self));
	if(!TSMILPageMaker_StartTransition(self, in_outline_pix, in_box)){
		TSMILPageMaker_TransitionCtxFinalize(self, in_outline_pix, in_box);
		return slim_false;
	}
	*inout_element_pix = res_pix;
	return slim_true;
}

static slim_bool
TSMILPageMaker_AppendTextElementWithTransition(TSMILPageMaker *self, slim_pix in_element_pix, slim_pix in_outline_pix,
											   TSMILBox *in_box, slim_pix in_trans_pix, slim_pix *inout_element_pix)
{
	return TSMILPageMaker_Class(self)->fAppendMediaProcSuper(self, in_element_pix, in_outline_pix, in_box, inout_element_pix);
}

static slim_bool
TSMILPageMaker_AppendMediaElementWithTransition(TSMILPageMaker *self, slim_pix in_element_pix, slim_pix in_outline_pix,
												TSMILBox *in_box, slim_pix in_trans_pix, slim_pix *inout_element_pix)
{
	return TSMILPageMaker_Class(self)->fAppendMediaWithTransitionProc(self, in_element_pix, in_outline_pix, in_box, in_trans_pix, inout_element_pix);
}

static slim_bool
TSMILPageMaker_AppendMediaElementWithTransitionDefault(TSMILPageMaker *self, slim_pix in_element_pix, slim_pix in_outline_pix,
													   TSMILBox *in_box, slim_pix in_trans_pix, slim_pix *inout_element_pix)
{
	switch(TSMILBox_SMIL_TKID(in_box)){
	case SLIM_TKID_SMILEL_img:
	case SLIM_TKID_SMILEL_animation:
		return TSMILPageMaker_AppendImageElementWithTransition(self, in_element_pix, in_outline_pix, in_box, in_trans_pix, inout_element_pix);
	case SLIM_TKID_SMILEL_text:
	case SLIM_TKID_SMILEL_textstream:
		return TSMILPageMaker_AppendTextElementWithTransition(self, in_element_pix, in_outline_pix, in_box, in_trans_pix, inout_element_pix);
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
}


slim_bool
TSMILPageMaker_IsTransitionAvailable(TSMILPageMaker *self, TSMILBox *in_box)
{
	SLIM_ASSERT(TSMILBox_IsSMILElem(in_box));

	if (!TSMILBox_IsMedia(in_box)) {
		return slim_false;
	}

	if (TSMILBox_IsTextMedia(in_box)) {
		if (in_box->uTextElement.fCorruptImagePix)
			return slim_false;
		return TSMILBox_TextElement_IsInclusionAvail(in_box, self);
	}

	if (TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_img || TSMILBox_IsImageAnimation(in_box)) {
		if (slim_pix_nil == in_box->uImageElement.fPageImage)
			return slim_false;
		if (TPageDepot_ImageInclusionFlag(TSMILPageMaker_PageDepot(self), in_box->uImageElement.fPageImage) & SLIM_IMAGEINC_NOTIMAGE) {
			return slim_false;
		}
	}

	return slim_true;
}

static slim_bool
TSMILPageMaker_AppendMediaElementTransition(TSMILPageMaker *self, slim_pix in_element_pix, slim_pix in_outline_pix,
											TSMILBox *in_box, slim_pix *inout_element_pix)
{
	slim_pix transition_pix;

	transition_pix = TSMILPageMaker_SearchTransitionPix(self, in_outline_pix, in_box, SLIM_TKID_SMILAT_transIn);

	if (transition_pix)
		return TSMILPageMaker_AppendMediaElementWithTransition(self, in_element_pix, in_outline_pix, in_box, transition_pix, inout_element_pix);
	else
		return TSMILPageMaker_Class(self)->fAppendMediaProcSuper(self, in_element_pix, in_outline_pix, in_box, inout_element_pix);
}

void
SMILPageMaker_TransitionInitialize (TSMILPageMakerClass *in_class)
{
	in_class->fAppendMediaProcSuper = in_class->fAppendMediaProc;
	in_class->fAppendMediaProc = TSMILPageMaker_AppendMediaElementTransition;
	in_class->fTransitionCtxNewProc = TTransitionCtx_DefaultNew;
	in_class->fAppendMediaWithTransitionProc = TSMILPageMaker_AppendMediaElementWithTransitionDefault;
	in_class->fStartTransOutProc = TSMILPageMaker_StartTransOutDefault;

	SMILPageMaker_TransitionTextInitialize(in_class);
	SMILPageMaker_TransitionAudioInitialize(in_class);
}




#endif /*SLIM_CONFIG_USE_SMIL*/
