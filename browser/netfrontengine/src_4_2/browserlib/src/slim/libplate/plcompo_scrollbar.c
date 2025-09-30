/*
	plcompo_scrollbar.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>

#ifdef SLIM_CONFIG_USE_PLATE

/*#define PLSCROLLBAR_DEBUG*/
#ifdef PLSCROLLBAR_DEBUG
#define PLSCROLLBAR_DP SLIM_DP
#else
#define PLSCROLLBAR_DP(arg) ((void)0)
#endif

#define PLSCROLLBAR_DEFAULT_COLOR_BASE			SLIM_COLOR_RGB(236, 233, 216)
#define PLSCROLLBAR_DEFAULT_COLOR_DARK_SHADOW	SLIM_COLOR_RGB(113, 111, 100)
#define PLSCROLLBAR_DEFAULT_COLOR_FACE			SLIM_COLOR_RGB(236, 233, 216)
#define PLSCROLLBAR_DEFAULT_COLOR_3DLIGHT		SLIM_COLOR_RGB(236, 233, 216)
#define PLSCROLLBAR_DEFAULT_COLOR_ARROW			SLIM_COLOR_RGB(  0,   0,   0)
#define PLSCROLLBAR_DEFAULT_COLOR_SHADOW		SLIM_COLOR_RGB(172, 168, 153)
#define PLSCROLLBAR_DEFAULT_COLOR_HIGHLIGHT		SLIM_COLOR_RGB(255, 255, 255)
#define PLSCROLLBAR_DEFAULT_COLOR_TRACK			SLIM_COLOR_RGB(180, 180, 176)

#define PLSCROLLBAR_3DLIGHTCOLOR_ADJUST			0x80
#define PLSCROLLBAR_ARROWCOLOR_ADJUST			0x80
#define PLSCROLLBAR_TRACKCOLOR_ADJUST			0x80
#define PLSCROLLBAR_FACECOLOR_ADJUST			0x80
#define PLSCROLLBAR_DARKSHADOWCOLOR_ADJUST		0x80
#define PLSCROLLBAR_LIGHTCOLOR_ADJUST			0x80
#define PLSCROLLBAR_HIGHLIGHTCOLOR_ADJUST		0x80
#define PLSCROLLBAR_SHADOWCOLOR_ADJUST			0x80

#define PLSCROLLBAR_PIXELMAPCACHE_DEFAULTSIZE	48

enum {
	PLSCROLLBAR_PIXELMAPCACHEID_NORTH_SOUTH = 0,
	PLSCROLLBAR_PIXELMAPCACHEID_WEST_EAST,
	PLSCROLLBAR_PIXELMAPCACHEID_NORTHWEST_NORTHEAST,
	PLSCROLLBAR_PIXELMAPCACHEID_SOUTHWEST_SOUTHEAST,
	PLSCROLLBAR_PIXELMAPCACHEID_NORTHWEST_SOUTHWEST,
	PLSCROLLBAR_PIXELMAPCACHEID_NORTHEAST_SOUTHEAST,
	PLSCROLLBAR_PIXELMAPCACHEIDS
};

#define PLSCROLLBAR_FLAG_NONE			0x0000
#define PLSCROLLBAR_FLAG_VERTICAL		0x0001
#define PLSCROLLBAR_FLAG_DOUBLE_BAR		0x0002
#define PLSCROLLBAR_FLAG_SHOW_BUTTON	0x0004
#define PLSCROLLBAR_FLAG_DRAG_IS_ACTIVE	0x0008

struct TPLScrollBarContext_ {
	slim_int fWidth;
	slim_int fStart;
	slim_int fLength;
	slim_int fDenom;
	slim_int fButtonDelta;
	slim_int fKnobMinSize;
	slim_int fFlag;
	slim_int fKnobMouseOrigin;
	slim_int fKnobMouseOriginPerDenom;
	slim_opaque fScrollProcAuxData;
	PLScrollProc fScrollProc;
	TPLScrollBarColors fColors;
	slim_int fDrawType;
};
typedef struct TPLScrollBarContext_ TPLScrollBarContext;


static void TPLClassScrollBar_SetInterface(TPLClass *in_cls);
static void TPLGlobal_ClassScrollBar_SetDefaultStyle(TPLGlobal *self);
static slim_int TPLScrollBar_GetDrawType(TPLPlate self);

slim_bool
TPLGlobal_ClassScrollBar_Initialize(TPLGlobal *self)
{
	TPLClass *cls;
	slim_int result;

	cls = PLClass_New();
	if (cls == slim_nil) {
		return slim_false;
	}
	result = TPLClass_Initialize(cls, PLATE_CLASSID_PLATE, sizeof(TPLScrollBarContext));
	if (result != SLIM_E_OK) {
		goto init_error;
	}
	TPLClass_SetType(cls, PLATE_CLASSTYPE_COMPO);
	/* skin */
	TPLClass_SetControlType(cls, PWS_CONTROLTYPE_SCROLLBAR);

	TPLGlobal_Class_Register(self, cls);
	TPLClassScrollBar_SetInterface(cls);
	/* style */
	TPLGlobal_ClassScrollBar_SetDefaultStyle(self);
	return slim_true;

init_error:
	TPLClass_Delete(cls);
	return slim_false;
}

void
TPLGlobal_ClassScrollBar_Finalize(TPLGlobal *self)
{
}

static void
TPLGlobal_ClassScrollBar_SetDefaultStyle(TPLGlobal *self)
{
	TPLClass *cls;
	TPLStyle *style;
	TPLScrollBarStyle *scrollbar_style;

	cls = TPLGlobal_Class_GetById(self, PLATE_CLASSID_SCROLLBAR);
	style = cls->fDefaultStyle;
	scrollbar_style = &style->u.fScrollBar;

	scrollbar_style->fColors.fBaseColor = PLSCROLLBAR_DEFAULT_COLOR_BASE;
	scrollbar_style->fColors.f3DLightColor = PLSCROLLBAR_DEFAULT_COLOR_3DLIGHT;
	scrollbar_style->fColors.fArrowColor = PLSCROLLBAR_DEFAULT_COLOR_ARROW;
	scrollbar_style->fColors.fDarkShadowColor = PLSCROLLBAR_DEFAULT_COLOR_DARK_SHADOW;
	scrollbar_style->fColors.fFaceColor = PLSCROLLBAR_DEFAULT_COLOR_FACE;
	scrollbar_style->fColors.fHighLightColor = PLSCROLLBAR_DEFAULT_COLOR_HIGHLIGHT;
	scrollbar_style->fColors.fShadowColor = PLSCROLLBAR_DEFAULT_COLOR_SHADOW;
	scrollbar_style->fColors.fTrackColor = PLSCROLLBAR_DEFAULT_COLOR_TRACK;
	scrollbar_style->fColors.fCrossAreaColor = PLSCROLLBAR_DEFAULT_COLOR_BASE;
	  
}

static slim_bool
TPLScrollBar_Initialize(TPLPlate self)
{
	TPLStyle *style;
	TPLScrollBarContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_SCROLLBAR));
	style = TPLPlate_GetClassStyle(self);

	ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
	ctx->fFlag = PLSCROLLBAR_FLAG_SHOW_BUTTON;
	ctx->fStart = 0;
	ctx->fLength = 0;
	ctx->fDenom = 1;
	ctx->fWidth = style->u.fScrollBar.fWidth;
	ctx->fKnobMinSize = style->u.fScrollBar.fKnobMinSize;
	ctx->fButtonDelta = 1;
	ctx->fKnobMouseOrigin = 0;
	ctx->fKnobMouseOriginPerDenom = 0;
	ctx->fScrollProcAuxData = slim_nil;
	ctx->fScrollProc = slim_nil;
	slim_memcpy(&ctx->fColors, &style->u.fScrollBar.fColors, sizeof(ctx->fColors));
	ctx->fDrawType = PWS_CONTROL_DRAWTYPE_DEFAULT;
	TPLPlate_UnlocateContext(self);

	return slim_true;
}

static void
TPLScrollBar_Finalize(TPLPlate self)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_SCROLLBAR));
}

static slim_bool
TPLScrollBar_SetControlInfo(TPLPlate self, TAWSControlInfo *in_info)
{
	iTPLPlate *iplate;
	TPLScrollBarContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_SCROLLBAR));

	ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
	SLIM_FLAG_OP(ctx, PLSCROLLBAR_FLAG_VERTICAL, in_info->fVertical);
	iplate = TPLPlate_Locate(self);
	TRect_SetXYWH(&iplate->fBoundRect, 0, 0, ctx->fWidth, ctx->fWidth);
	TPLPlate_Unlocate(self);
	TPLPlate_UnlocateContext(self);

	return slim_true;
}

static slim_bool
TPLScrollBar_SetControlValue(TPLPlate self, TPageInputValue *in_value)
{
	slim_bool done;
	TPLScrollBarContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_SCROLLBAR));

	done = slim_false;
	switch (in_value->fValueType){
	case SLIM_PAGEINPUT_VALUE_SCROLLBAR:
		ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
		ctx->fStart = in_value->u.fScrollBar.fStart;
		ctx->fLength = in_value->u.fScrollBar.fLength;
		ctx->fDenom = in_value->u.fScrollBar.fDenom;
		TPLPlate_UnlocateContext(self);
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_SCROLLBARCOLOR:
		ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
		ctx->fColors.f3DLightColor = in_value->u.fScrollBarColor.f3DLight;
		ctx->fColors.fArrowColor = in_value->u.fScrollBarColor.fArrow;
		ctx->fColors.fBaseColor = in_value->u.fScrollBarColor.fBase;
		ctx->fColors.fDarkShadowColor = in_value->u.fScrollBarColor.fDarkShadow;
		ctx->fColors.fFaceColor = in_value->u.fScrollBarColor.fFace;
		ctx->fColors.fHighLightColor = in_value->u.fScrollBarColor.fHighLight;
		ctx->fColors.fShadowColor = in_value->u.fScrollBarColor.fShadow;
		TPLPlate_UnlocateContext(self);
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_DISABLED:
		if (TPLPlate_GetDisabled(self) != in_value->u.fDisabled) {
			TPLPlate_SetDisabled(self, in_value->u.fDisabled);
		}
		done = slim_true;
		break;
	}

	return done;
}

static slim_bool
TPLScrollBar_GetControlValue(TPLPlate self, TPageInputValue *out_value)
{
	slim_bool done;
	TPLScrollBarContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_SCROLLBAR));

	done = slim_false;
	switch (out_value->fValueType){
	case SLIM_PAGEINPUT_VALUE_SCROLLBAR:
		ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
		out_value->u.fScrollBar.fStart = ctx->fStart;
		out_value->u.fScrollBar.fLength = ctx->fLength;
		out_value->u.fScrollBar.fDenom = ctx->fDenom;
		TPLPlate_UnlocateContext(self);
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_NATURALSIZE:
		break;
	}
	return done;
}

void
TPLScrollBar_SetWidth(TPLPlate self, slim_int in_width)
{
	TPLScrollBarContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_SCROLLBAR));

	ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
	ctx->fWidth = in_width;
	TPLPlate_UnlocateContext(self);
}

slim_int
TPLScrollBar_GetWidth(TPLPlate self)
{
	slim_int width;
	TPLScrollBarContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_SCROLLBAR));

	ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
	width = ctx->fWidth;
	TPLPlate_UnlocateContext(self);
	return width;
}

static void
TPLScrollBar_SetDragging(TPLPlate self, slim_bool in_dragging)
{
	TPLScrollBarContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_SCROLLBAR));

	ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
	SLIM_FLAG_OP(ctx, PLSCROLLBAR_FLAG_DRAG_IS_ACTIVE, in_dragging);
	TPLPlate_UnlocateContext(self);
}

slim_bool
TPLScrollBar_IsDragging(TPLPlate self)
{
	slim_bool dragging;
	TPLScrollBarContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_SCROLLBAR));

	ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
	dragging = SLIM_FLAG_CK(ctx, PLSCROLLBAR_FLAG_DRAG_IS_ACTIVE) ? slim_true : slim_false;
	TPLPlate_UnlocateContext(self);
	return dragging;
}

slim_bool
TPLScrollBar_IsVertical(TPLPlate self)
{
	slim_bool vertical;
	TPLScrollBarContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_SCROLLBAR));

	ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
	vertical = SLIM_FLAG_CK(ctx, PLSCROLLBAR_FLAG_VERTICAL) ? slim_true : slim_false;
	TPLPlate_UnlocateContext(self);
	return vertical;
}

static void
TPLScrollBar_Show(TPLPlate self, slim_bool in_show)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_SCROLLBAR));

	TPLPlate_SetShow(self, in_show);

	if (!in_show){
		TPLScrollBar_SetDragging(self, slim_false);
		if (TPL_GetCapturing(TPLPlate_GetPL(self)) == self){
			TPL_ReleaseCapture(TPLPlate_GetPL(self));
		}
	}
}

void
TPLScrollBar_SetDoubleBar(TPLPlate self, slim_bool in_double_bar)
{
	TPLScrollBarContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_SCROLLBAR));

	ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
	SLIM_FLAG_OP(ctx, PLSCROLLBAR_FLAG_DOUBLE_BAR, in_double_bar);
	TPLPlate_UnlocateContext(self);
}

void
TPLScrollBar_SetShowButton(TPLPlate self, slim_bool in_show_button)
{
	TPLScrollBarContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_SCROLLBAR));

	ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
	SLIM_FLAG_OP(ctx, PLSCROLLBAR_FLAG_SHOW_BUTTON, in_show_button);
	TPLPlate_UnlocateContext(self);
}

void
TPLScrollBar_SetScrollBarProc(TPLPlate self, PLScrollProc in_scrollbar_proc, slim_opaque in_aux_data)
{
	TPLScrollBarContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_SCROLLBAR));

	ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
	ctx->fScrollProc = in_scrollbar_proc;
	ctx->fScrollProcAuxData = in_aux_data;
	TPLPlate_UnlocateContext(self);
}

void
TPLScrollBar_SetButtonDelta(TPLPlate self, slim_int in_delta)
{
	TPLScrollBarContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_SCROLLBAR));

	ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
	ctx->fButtonDelta = in_delta;
	TPLPlate_UnlocateContext(self);
}

void
TPLScrollBar_SetKnobMinSize(TPLPlate self, slim_int in_size)
{
  	TPLScrollBarContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_SCROLLBAR));
	SLIM_ASSERT(in_size >= 0);

	ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
	ctx->fKnobMinSize = in_size;
	TPLPlate_UnlocateContext(self);
}

static slim_bool
PLScrollBar_MakePixelMapCache(TPLSkin in_skin, slim_int in_id, slim_int in_width, slim_int in_height)
{
	TRect dest_rect;
	TRect pixmap_rect;
	TRect rect1, rect2, rect3;
	TRect temp_rect;
	TWWWPixelMap *orig_pixmap;
	TWWWPixelMap *pixmap;
	slim_bool ret;
	slim_int dest_rect_offset_x, dest_rect_offset_y;
	slim_int dest_rect_size_adjust_width, dest_rect_size_adjust_height;
	slim_int skin_pos1, skin_pos2, skin_pos3;

	orig_pixmap = TPLSkin_GetPixelMap(in_skin);
#ifdef PLATE_CONFIG_USE_SCROLLBAR_SKINCACHE
	/* DO NOTHING */
#else
	if (!TWWWPixelMap_IsAllOpaque(orig_pixmap)){
		return slim_false;
	}
#endif

	ret = slim_false;
	pixmap = slim_memory_alloc(sizeof(TWWWPixelMap));
	if (pixmap){
		switch (in_id){
		case PLSCROLLBAR_PIXELMAPCACHEID_NORTH_SOUTH:
			skin_pos1 = PLATE_SKIN_POSITION_NORTH;
			skin_pos2 = PLATE_SKIN_POSITION_CENTER;
			skin_pos3 = PLATE_SKIN_POSITION_SOUTH;
			break;
		case PLSCROLLBAR_PIXELMAPCACHEID_WEST_EAST:
			skin_pos1 = PLATE_SKIN_POSITION_WEST;
			skin_pos2 = PLATE_SKIN_POSITION_CENTER;
			skin_pos3 = PLATE_SKIN_POSITION_EAST;
			break;
		case PLSCROLLBAR_PIXELMAPCACHEID_NORTHWEST_NORTHEAST:
			skin_pos1 = PLATE_SKIN_POSITION_NORTH_WEST;
			skin_pos2 = PLATE_SKIN_POSITION_NORTH;
			skin_pos3 = PLATE_SKIN_POSITION_NORTH_EAST;
			break;
		case PLSCROLLBAR_PIXELMAPCACHEID_SOUTHWEST_SOUTHEAST:
			skin_pos1 = PLATE_SKIN_POSITION_SOUTH_WEST;
			skin_pos2 = PLATE_SKIN_POSITION_SOUTH;
			skin_pos3 = PLATE_SKIN_POSITION_SOUTH_EAST;
			break;
		case PLSCROLLBAR_PIXELMAPCACHEID_NORTHWEST_SOUTHWEST:
			skin_pos1 = PLATE_SKIN_POSITION_NORTH_WEST;
			skin_pos2 = PLATE_SKIN_POSITION_WEST;
			skin_pos3 = PLATE_SKIN_POSITION_SOUTH_WEST;
			break;
		case PLSCROLLBAR_PIXELMAPCACHEID_NORTHEAST_SOUTHEAST:
			skin_pos1 = PLATE_SKIN_POSITION_NORTH_EAST;
			skin_pos2 = PLATE_SKIN_POSITION_EAST;
			skin_pos3 = PLATE_SKIN_POSITION_SOUTH_EAST;
			break;
		default:
			SLIM_ASSERT(slim_false);
			return slim_false;
		}
		TPLSkin_GetSrcRect(in_skin, skin_pos1, &rect1);
		TPLSkin_GetSrcRect(in_skin, skin_pos2, &rect2);
		TPLSkin_GetSrcRect(in_skin, skin_pos3, &rect3);
		switch (in_id){
		case PLSCROLLBAR_PIXELMAPCACHEID_NORTH_SOUTH:
			TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_WEST, &temp_rect);
			dest_rect_offset_x = temp_rect.fWidth;
			TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_EAST, &temp_rect);
			dest_rect_size_adjust_width = dest_rect_offset_x + temp_rect.fWidth;
			dest_rect_offset_y = 0;
			dest_rect_size_adjust_height = 0;
			break;
		case PLSCROLLBAR_PIXELMAPCACHEID_WEST_EAST:
			dest_rect_offset_x = 0;
			dest_rect_size_adjust_width = 0;
			TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_NORTH, &temp_rect);
			dest_rect_offset_y = temp_rect.fHeight;
			TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_SOUTH, &temp_rect);
			dest_rect_size_adjust_height = dest_rect_offset_y + temp_rect.fHeight;
			break;
		case PLSCROLLBAR_PIXELMAPCACHEID_NORTHWEST_NORTHEAST:
		case PLSCROLLBAR_PIXELMAPCACHEID_NORTHWEST_SOUTHWEST:
		case PLSCROLLBAR_PIXELMAPCACHEID_NORTHEAST_SOUTHEAST:
		case PLSCROLLBAR_PIXELMAPCACHEID_SOUTHWEST_SOUTHEAST:
			dest_rect_offset_x = 0;
			dest_rect_offset_y = 0;
			dest_rect_size_adjust_width = 0;
			dest_rect_size_adjust_height = 0;
			break;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
		default:
			SLIM_ASSERT(slim_false);
			return slim_false;
#endif
		}
		dest_rect_offset_x = -dest_rect_offset_x;
		dest_rect_offset_y = -dest_rect_offset_y;
		TWWWPixelMap_Initialize(pixmap, orig_pixmap->fPixelMapClassPool);
		TWWWPixelMap_SetType(pixmap, PLPlate_GetPixelMapSameType(orig_pixmap));
		TWWWPixelMap_SetSize(pixmap, in_width, in_height);
		pixmap->fValidLines = in_height;
		if (TWWWPixelMap_AllocPixels(pixmap)){
			TRect_SetXYWH(&pixmap_rect, 0, 0, in_width, in_height);
			TPLSkin_GetDestRect(in_skin, skin_pos1, &pixmap_rect, &dest_rect);
			dest_rect.fX += dest_rect_offset_x;
			dest_rect.fWidth += dest_rect_size_adjust_width;
			dest_rect.fY += dest_rect_offset_y;
			dest_rect.fHeight += dest_rect_size_adjust_height;
			PLPlate_InjectionTilePixelMapToPixelMap(pixmap, orig_pixmap,
													&dest_rect, &rect1, slim_true, slim_true);
			TPLSkin_GetDestRect(in_skin, skin_pos2, &pixmap_rect, &dest_rect);
			dest_rect.fX += dest_rect_offset_x;
			dest_rect.fWidth += dest_rect_size_adjust_width;
			dest_rect.fY += dest_rect_offset_y;
			dest_rect.fHeight += dest_rect_size_adjust_height;
			PLPlate_InjectionTilePixelMapToPixelMap(pixmap, orig_pixmap,
													&dest_rect, &rect2, slim_true, slim_true);
			TPLSkin_GetDestRect(in_skin, skin_pos3, &pixmap_rect, &dest_rect);
			dest_rect.fX += dest_rect_offset_x;
			dest_rect.fWidth += dest_rect_size_adjust_width;
			dest_rect.fY += dest_rect_offset_y;
			dest_rect.fHeight += dest_rect_size_adjust_height;
			PLPlate_InjectionTilePixelMapToPixelMap(pixmap, orig_pixmap,
													&dest_rect, &rect3, slim_true, slim_true);

			ret = TPLSkin_Cache_MakePixelMapCustom(in_skin, pixmap, in_id, in_width, in_height);
		}
	}
	if (!ret){
		if (pixmap){
			TWWWPixelMap_Finalize(pixmap);
			slim_memory_free(pixmap);
		}
	}

	return ret;
}

static slim_bool
TPLScrollBar_CalcKnobGeometries(TPLPlate self, slim_int in_barwhole, slim_int *out_start, slim_int *out_length)
{
	TPLScrollBarContext *ctx;
	slim_bool ret;
	slim_decimal_fixed_point dfp_barwhole;
	slim_decimal_fixed_point dfp_knobminsize;
	slim_decimal_fixed_point dfp_length;
	slim_decimal_fixed_point dfp_start;
	slim_decimal_fixed_point dfp_ratio;
	slim_int barwhole, start, length;
	
	ret = slim_false;
	barwhole = in_barwhole;
	ctx = TPLPlate_LocateContext(self);
	SLIM_ASSERT(ctx->fKnobMinSize >= 0);
	if (barwhole >= ctx->fKnobMinSize){
		if (ctx->fDenom <= 0 || ctx->fDenom == ctx->fLength || ctx->fDenom < (ctx->fStart + ctx->fLength)){
			goto escape;
		}
		/* start = barwhole * ctx->fStart / ctx->fDenom */
		dfp_start = SLIM_DECIMAL_FIXED_POINT(ctx->fStart, ctx->fDenom);
		dfp_start = SLIM_DECIMAL_FIXED_POINT_IMUL(dfp_start, barwhole);

		/* length = barwhole * ctx->fLength / ctx->fDenom */
		dfp_length = SLIM_DECIMAL_FIXED_POINT(ctx->fLength, ctx->fDenom);
		dfp_length = SLIM_DECIMAL_FIXED_POINT_IMUL(dfp_length, barwhole);

		dfp_knobminsize = SLIM_DECIMAL_FIXED_POINT(ctx->fKnobMinSize, 1);
		if (dfp_length < dfp_knobminsize){
			/* start = (barwhole - (ctx->fKnobMinSize - length)) * ctx->fStart / ctx->fDenom */
			dfp_barwhole = SLIM_DECIMAL_FIXED_POINT(barwhole, 1);
			dfp_ratio = SLIM_DECIMAL_FIXED_POINT(ctx->fStart, ctx->fDenom);
			dfp_start = dfp_barwhole - (dfp_knobminsize - dfp_length);
			dfp_start = SLIM_DECIMAL_FIXED_POINT_MUL(dfp_start, dfp_ratio);

			/* length = ctx->fKnobMinSize */
			dfp_length = dfp_knobminsize;
		}
		start = SLIM_DECIMAL_FIXED_POINT_INT(dfp_start);
		length = SLIM_DECIMAL_FIXED_POINT_INT(dfp_length);
		if((ctx->fStart + ctx->fLength) == ctx->fDenom){
			start += 1;
		}
	}else{
		goto escape;
	}
	if (length <= 0){
		goto escape;
	}
	SLIM_ASSERT(length <= barwhole);
	SLIM_ASSERT(barwhole > 0);
	*out_start = start;
	*out_length = length;
	ret = slim_true;
escape:
	TPLPlate_UnlocateContext(self);
	return ret;
}

static void
TPLScrollBar_CalcScrollbarGeometries(TPLPlate self, TRect *out_button1_rect, TRect *out_button2_rect,
									 TRect *out_barwhole_rect, TRect *out_crossarea_rect)
{
	TPLScrollBarContext *ctx;
	TRect bound_rect;
	slim_int scrollbar_width;
	slim_bool need_stretch;

	TRect_SetXYWH(out_button1_rect, 0, 0, 0, 0);
	TRect_SetXYWH(out_button2_rect, 0, 0, 0, 0);
	TRect_SetXYWH(out_crossarea_rect, 0, 0, 0, 0);
	TPLPlate_GetBoundRect(self, &bound_rect);
	scrollbar_width = TPLScrollBar_GetWidth(self);

	ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
	if (SLIM_FLAG_CK(ctx, PLSCROLLBAR_FLAG_VERTICAL)) {
		/* cross area */
		if (SLIM_FLAG_CK(ctx, PLSCROLLBAR_FLAG_DOUBLE_BAR)) {
			if (bound_rect.fHeight < scrollbar_width) {
				TRect_SetRect(out_crossarea_rect, &bound_rect);
			}else{
				TRect_SetXYWH(out_crossarea_rect, bound_rect.fX, bound_rect.fY + bound_rect.fHeight - scrollbar_width,
							  scrollbar_width, scrollbar_width);
			}
			bound_rect.fHeight -= scrollbar_width;
		}
		if (SLIM_FLAG_CK(ctx, PLSCROLLBAR_FLAG_SHOW_BUTTON)) {
			need_stretch = (bound_rect.fHeight < (scrollbar_width * 2)) ? slim_true : slim_false;
			if (need_stretch){
				/* up */
				TRect_SetXYWH(out_button1_rect, bound_rect.fX, bound_rect.fY,
							  scrollbar_width, bound_rect.fHeight / 2);
				/* down */
				TRect_SetXYWH(out_button2_rect, bound_rect.fX, bound_rect.fY + out_button1_rect->fHeight,
							  scrollbar_width, bound_rect.fHeight - out_button1_rect->fHeight);
			}else{
				/* up */
				TRect_SetXYWH(out_button1_rect, bound_rect.fX, bound_rect.fY,
							  scrollbar_width, scrollbar_width);
				/* down */
				TRect_SetXYWH(out_button2_rect, bound_rect.fX, bound_rect.fY + bound_rect.fHeight - scrollbar_width,
							  scrollbar_width, scrollbar_width);
			}
		}
		/* barwhole */
		out_barwhole_rect->fX = bound_rect.fX;
		out_barwhole_rect->fY = bound_rect.fY + out_button1_rect->fHeight;
		out_barwhole_rect->fWidth = scrollbar_width;
		out_barwhole_rect->fHeight = bound_rect.fHeight - out_button1_rect->fHeight - out_button2_rect->fHeight;
	}else{
		/* horizontal */
		if (SLIM_FLAG_CK(ctx, PLSCROLLBAR_FLAG_DOUBLE_BAR)) {
			if (TPLPlate_IsRTL(self)){
				bound_rect.fX += scrollbar_width;
			}
			bound_rect.fWidth -= scrollbar_width;
		}
		if (SLIM_FLAG_CK(ctx, PLSCROLLBAR_FLAG_SHOW_BUTTON)) {
			need_stretch = (bound_rect.fWidth < (scrollbar_width * 2)) ? slim_true : slim_false;
			if (need_stretch){
				/* left */
				TRect_SetXYWH(out_button1_rect, bound_rect.fX, bound_rect.fY,
							  bound_rect.fWidth / 2, scrollbar_width);
				/* right */
				TRect_SetXYWH(out_button2_rect, bound_rect.fX + out_button1_rect->fWidth, bound_rect.fY,
							  bound_rect.fWidth - out_button1_rect->fWidth, scrollbar_width);
			}else{
				/* left */
				TRect_SetXYWH(out_button1_rect, bound_rect.fX, bound_rect.fY,
							  scrollbar_width, scrollbar_width);
				/* right */
				TRect_SetXYWH(out_button2_rect, bound_rect.fX + bound_rect.fWidth - scrollbar_width,
							  bound_rect.fY, scrollbar_width, scrollbar_width);
			}
		}
		/* barwhole */
		out_barwhole_rect->fX = bound_rect.fX + out_button1_rect->fWidth;
		out_barwhole_rect->fY = bound_rect.fY;
		out_barwhole_rect->fWidth = bound_rect.fWidth - out_button1_rect->fWidth - out_button2_rect->fWidth;
		out_barwhole_rect->fHeight = scrollbar_width;
	}
	TPLPlate_UnlocateContext(self);
}

static slim_bool
TPLScrollBar_DrawSeparateSkinByCache(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane, TPLSkin in_skin,
									 TRect *in_rect, slim_bool in_vertical)
{
	TRect center_rect;
	TRect head_rect;
	TRect tail_rect;
	TRect temp_rect;
	TWWWPixelMap *cached_center_pixmap;
	TWWWPixelMap *cached_head_pixmap;
	TWWWPixelMap *cached_tail_pixmap;
	slim_int cache_width, cache_height;
	slim_int center_id, head_id, tail_id;
	slim_int north_height, south_height;
	slim_int west_width, east_width;

	SLIM_ASSERT(TPLSkin_Cache_GetEnabled(in_skin));

	cached_head_pixmap = slim_nil;
	cached_center_pixmap = slim_nil;
	cached_tail_pixmap = slim_nil;

	if (in_vertical){
		head_id = PLSCROLLBAR_PIXELMAPCACHEID_NORTHWEST_NORTHEAST;
		center_id = PLSCROLLBAR_PIXELMAPCACHEID_WEST_EAST;
		tail_id = PLSCROLLBAR_PIXELMAPCACHEID_SOUTHWEST_SOUTHEAST;
	}else{
		head_id = PLSCROLLBAR_PIXELMAPCACHEID_NORTHWEST_SOUTHWEST;
		center_id = PLSCROLLBAR_PIXELMAPCACHEID_NORTH_SOUTH;
		tail_id = PLSCROLLBAR_PIXELMAPCACHEID_NORTHEAST_SOUTHEAST;
	}
	/* head(top/left) */
	if (in_vertical){
		TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_NORTH, &temp_rect);
		cache_width = in_rect->fWidth;
		cache_height = temp_rect.fHeight;
	}else{
		TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_WEST, &temp_rect);
		cache_width = temp_rect.fWidth;
		cache_height = in_rect->fHeight;
	}
	cached_head_pixmap = TPLSkin_Cache_GetPixelMapCustom(in_skin, head_id, cache_width, cache_height);
	if (!cached_head_pixmap){
		if (PLScrollBar_MakePixelMapCache(in_skin, head_id, cache_width, cache_height)){
			cached_head_pixmap = TPLSkin_Cache_GetPixelMapCustom(in_skin, head_id, cache_width, cache_height);
		}else{
			return slim_false;
		}
	}
	/* center */
	if (in_vertical){
		cache_width = in_rect->fWidth;
		cache_height = PLSCROLLBAR_PIXELMAPCACHE_DEFAULTSIZE;
	}else{
		cache_width = PLSCROLLBAR_PIXELMAPCACHE_DEFAULTSIZE;
		cache_height = in_rect->fHeight;
	}
	cached_center_pixmap = TPLSkin_Cache_GetPixelMapCustom(in_skin, center_id, cache_width, cache_height);
	if (!cached_center_pixmap){
		if (PLScrollBar_MakePixelMapCache(in_skin, center_id, cache_width, cache_height)){
			cached_center_pixmap = TPLSkin_Cache_GetPixelMapCustom(in_skin, center_id, cache_width, cache_height);
		}else{
			return slim_false;
		}
	}
	/* tail(bottom/right) */
	if (in_vertical){
		TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_SOUTH, &temp_rect);
		cache_width = in_rect->fWidth;
		cache_height = temp_rect.fHeight;
	}else{
		TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_EAST, &temp_rect);
		cache_width = temp_rect.fWidth;
		cache_height = in_rect->fHeight;
	}
	cached_tail_pixmap = TPLSkin_Cache_GetPixelMapCustom(in_skin, tail_id, cache_width, cache_height);
	if (!cached_tail_pixmap){
		if (PLScrollBar_MakePixelMapCache(in_skin, tail_id, cache_width, cache_height)){
			cached_tail_pixmap = TPLSkin_Cache_GetPixelMapCustom(in_skin, tail_id, cache_width, cache_height);
		}else{
			return slim_false;
		}
	}
	/* draw */
	if (cached_center_pixmap && cached_head_pixmap && cached_tail_pixmap){
		/* head */
		TRect_SetRect(&head_rect, in_rect);
		if (in_vertical){
			TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_NORTH, &temp_rect);
			head_rect.fHeight = SLIM_MIN(temp_rect.fHeight, head_rect.fHeight);
		}else{
			TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_WEST, &temp_rect);
			head_rect.fWidth = SLIM_MIN(temp_rect.fWidth, head_rect.fWidth);
		}
		if (head_rect.fWidth > 0 && head_rect.fHeight > 0){
			TPLPlate_DrawPixelMap(in_pane, in_dc, cached_head_pixmap, &head_rect);
		}else{
			head_rect.fWidth = head_rect.fHeight = 0;
		}
		/* center */
		TRect_SetRect(&center_rect, in_rect);
		if (in_vertical){
			TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_NORTH, &temp_rect);
			north_height = temp_rect.fHeight;
			TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_SOUTH, &temp_rect);
			south_height = temp_rect.fHeight;
			center_rect.fY += north_height;
			center_rect.fHeight -= north_height + south_height;
		}else{
			TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_WEST, &temp_rect);
			west_width = temp_rect.fWidth;
			TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_EAST, &temp_rect);
			east_width = temp_rect.fWidth;
			center_rect.fX += west_width;
			center_rect.fWidth -= west_width + east_width;
		}
		if (center_rect.fWidth > 0 && center_rect.fHeight > 0){
			TPLPlate_TilePixelMap(in_pane, in_dc, cached_center_pixmap, &center_rect, 0, 0, slim_true, slim_true);
		}else{
			center_rect.fWidth = center_rect.fHeight = 0;
		}
		/* tail */
		TRect_SetRect(&tail_rect, in_rect);
		if (in_vertical){
			tail_rect.fY += head_rect.fHeight + center_rect.fHeight;
			TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_SOUTH, &temp_rect);
			tail_rect.fHeight = SLIM_MIN(temp_rect.fHeight, tail_rect.fHeight - head_rect.fHeight - center_rect.fHeight);
		}else{
			tail_rect.fX += head_rect.fWidth + center_rect.fWidth;
			TPLSkin_GetSrcRect(in_skin, PLATE_SKIN_POSITION_EAST, &temp_rect);
			tail_rect.fWidth = SLIM_MIN(temp_rect.fWidth, tail_rect.fWidth - head_rect.fWidth - center_rect.fWidth);
		}
		if (tail_rect.fWidth > 0 && tail_rect.fHeight > 0){
			TPLPlate_DrawPixelMap(in_pane, in_dc, cached_tail_pixmap, &tail_rect);
		}
		return slim_true;
	}
	return slim_false;
}

static void
TPLScrollBar_DrawSeparateSkin(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane, TPLSkin in_skin,
							  TRect *in_rect, slim_bool in_vertical)
{
	if (TPLSkin_Cache_GetEnabled(in_skin)){
		if (TPLScrollBar_DrawSeparateSkinByCache(self, in_dc, in_pane, in_skin, in_rect, in_vertical)){
			return;
		}
	}
	TPLPlate_DrawSkin(in_pane, in_dc, in_skin, in_rect);
}

static void
TPLScrollBar_DrawSkin(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TColor crossarea_color;
	TColor track_color;
	TPLClass *cls;
	TPLGlobal *global;
	TPLScrollBarContext *ctx;
	TPLSkin skin;
	TPLSkin knob_skin;
	TPLSkin background_skin;
	TRect barwhole_rect;
	TRect button1_rect;
	TRect button2_rect;
	TRect crossarea_rect;
	TRect knob_rect;
	TRect rect;
	TRect temp_rect;
	slim_bool doublebar;
	slim_bool show_button;
	slim_bool vertical;
	slim_int start, length, width;
	slim_int state;
	slim_int north_height, south_height;
	slim_int west_width, east_width;
	slim_bool is_all_opaque;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_SCROLLBAR));

	cls = TPLPlate_GetClass(self);
	global = TPLPlate_GetGlobal(self);

	ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
	width = ctx->fWidth;
	show_button = SLIM_FLAG_CK(ctx, PLSCROLLBAR_FLAG_SHOW_BUTTON) ? slim_true : slim_false;
	vertical = SLIM_FLAG_CK(ctx, PLSCROLLBAR_FLAG_VERTICAL) ? slim_true : slim_false;
	doublebar = SLIM_FLAG_CK(ctx, PLSCROLLBAR_FLAG_DOUBLE_BAR) ? slim_true : slim_false;
	crossarea_color = ctx->fColors.fCrossAreaColor;
	track_color = ctx->fColors.fTrackColor;
	TPLPlate_UnlocateContext(self);

	if (width < 1){
		return;
	}

	if (TPLPlate_GetDisabled(self)){
		state = PWS_STATEFLAG_DISABLED;
	}else{
		state = PWS_STATEFLAG_NORMAL;
	}

	TPLScrollBar_CalcScrollbarGeometries(self, &button1_rect, &button2_rect, &barwhole_rect, &crossarea_rect);

	if (vertical){
		/* Cross area */
		if (doublebar){
			skin = TPLGlobal_Class_GetSkin(global, cls, state, PWS_SKIN_SCROLLBAR_ID_CROSSAREA, width);
			if (skin){
				TPLPlate_DrawSkin(in_pane, in_dc, skin, &crossarea_rect);
			}else{
				TPLPlate_FillRect(in_pane, in_dc, &crossarea_rect, crossarea_color);
			}
		}
		if (show_button){
			/* Up */
			if (button1_rect.fHeight > 0){
				skin = TPLGlobal_Class_GetSkin(global, cls, state, PWS_SKIN_SCROLLBAR_ID_V_UP, width);
				if (skin){
					TPLPlate_DrawSkin(in_pane, in_dc, skin, &button1_rect);
				}
			}
			/* Down */
			if (button2_rect.fHeight > 0){
				skin = TPLGlobal_Class_GetSkin(global, cls, state, PWS_SKIN_SCROLLBAR_ID_V_DOWN, width);
				if (skin){
					TPLPlate_DrawSkin(in_pane, in_dc, skin, &button2_rect);
				}
			}
		}
		/* Bar */
		background_skin = TPLGlobal_Class_GetSkin(global, cls, state, PWS_SKIN_SCROLLBAR_ID_V_BACK, width);
		knob_skin = TPLGlobal_Class_GetSkin(global, cls, state, PWS_SKIN_SCROLLBAR_ID_V_BAR, width);
#ifdef PLATE_CONFIG_USE_SCROLLBAR_SKINCACHE
		is_all_opaque = slim_true;
#else
		is_all_opaque = TWWWPixelMap_IsAllOpaque(TPLSkin_GetPixelMap(knob_skin));
#endif
		if (TPLScrollBar_CalcKnobGeometries(self, barwhole_rect.fHeight, &start, &length)){
			if (is_all_opaque){
				if (background_skin){
					TPLSkin_GetSrcRect(background_skin, PLATE_SKIN_POSITION_SOUTH, &temp_rect);
					south_height = temp_rect.fHeight;
					TPLSkin_GetSrcRect(background_skin, PLATE_SKIN_POSITION_NORTH, &temp_rect);
					north_height = temp_rect.fHeight;
				}else{
					south_height = 0;
					north_height = 0;
				}
				/* Background */
				if (length > north_height && length > south_height){
					if (start > 0){
						TRect_SetXYWH(&rect, barwhole_rect.fX, barwhole_rect.fY, barwhole_rect.fWidth, start);
						rect.fHeight += south_height;
						if (background_skin){
							TPLScrollBar_DrawSeparateSkin(self, in_dc, in_pane, background_skin, &rect, vertical);
						}else{
							TPLPlate_FillRect(in_pane, in_dc, &rect, track_color);
						}
					}
					if ((barwhole_rect.fHeight - start - length) > 0){
						TRect_SetXYWH(&rect, barwhole_rect.fX, barwhole_rect.fY + start + length,
									  barwhole_rect.fWidth, barwhole_rect.fHeight - start - length);
						rect.fY -= north_height;
						rect.fHeight += north_height;
						if (background_skin){
							TPLScrollBar_DrawSeparateSkin(self, in_dc, in_pane, background_skin, &rect, vertical);
						}else{
							TPLPlate_FillRect(in_pane, in_dc, &rect, track_color);
						}
					}
				}else{
					if (barwhole_rect.fHeight > 0){
						if (background_skin){
							TPLScrollBar_DrawSeparateSkin(self, in_dc, in_pane, background_skin, &barwhole_rect, vertical);
						}else{
							TPLPlate_FillRect(in_pane, in_dc, &barwhole_rect, track_color);
						}
					}
				}
				/* knob */
				if (knob_skin){
					TRect_SetXYWH(&knob_rect, barwhole_rect.fX, barwhole_rect.fY + start, width, length);
					TPLScrollBar_DrawSeparateSkin(self, in_dc, in_pane, knob_skin, &knob_rect, vertical);
				}
			}else{
				/* Background */
				if (barwhole_rect.fHeight > 0){
					if (background_skin){
						TPLScrollBar_DrawSeparateSkin(self, in_dc, in_pane, background_skin, &barwhole_rect, vertical);
					}else{
						TPLPlate_FillRect(in_pane, in_dc, &barwhole_rect, track_color);
					}
				}
				/* knob */
				if (knob_skin){
					TRect_SetXYWH(&knob_rect, barwhole_rect.fX, barwhole_rect.fY + start, width, length);
					TPLScrollBar_DrawSeparateSkin(self, in_dc, in_pane, knob_skin, &knob_rect, vertical);
				}
			}
		}else{
			/* Background */
			if (barwhole_rect.fHeight > 0){
				if (background_skin){
					TPLScrollBar_DrawSeparateSkin(self, in_dc, in_pane, background_skin, &barwhole_rect, vertical);
				}else{
					TPLPlate_FillRect(in_pane, in_dc, &barwhole_rect, track_color);
				}
			}
		}
	}else{					   /* horizontal */
		if (show_button){
			/* Left */
			if (button1_rect.fWidth > 0){
				skin = TPLGlobal_Class_GetSkin(global, cls, state, PWS_SKIN_SCROLLBAR_ID_H_LEFT, width);
				if (skin){
					TPLPlate_DrawSkin(in_pane, in_dc, skin, &button1_rect);
				}
			}
			/* Right */
			if (button2_rect.fWidth > 0){
				skin = TPLGlobal_Class_GetSkin(global, cls, state, PWS_SKIN_SCROLLBAR_ID_H_RIGHT, width);
				if (skin){
					TPLPlate_DrawSkin(in_pane, in_dc, skin, &button2_rect);
				}
			}
		}
		/* Bar */
		background_skin = TPLGlobal_Class_GetSkin(global, cls, state, PWS_SKIN_SCROLLBAR_ID_H_BACK, width);
		knob_skin = TPLGlobal_Class_GetSkin(global, cls, state, PWS_SKIN_SCROLLBAR_ID_H_BAR, width);
#ifdef PLATE_CONFIG_USE_SCROLLBAR_SKINCACHE
		is_all_opaque = slim_true;
#else
		is_all_opaque = TWWWPixelMap_IsAllOpaque(TPLSkin_GetPixelMap(knob_skin));
#endif
		if (TPLScrollBar_CalcKnobGeometries(self, barwhole_rect.fWidth, &start, &length)){
			if (is_all_opaque){
				if (background_skin){
					TPLSkin_GetSrcRect(background_skin, PLATE_SKIN_POSITION_EAST, &temp_rect);
					east_width = temp_rect.fWidth;
					TPLSkin_GetSrcRect(background_skin, PLATE_SKIN_POSITION_WEST, &temp_rect);
					west_width = temp_rect.fWidth;
				}else{
					east_width = 0;
					west_width = 0;
				}
				/* Background */
				if (length > east_width && length > west_width){
					if (start > 0){
						TRect_SetXYWH(&rect, barwhole_rect.fX, barwhole_rect.fY, start , barwhole_rect.fHeight);
						rect.fWidth += east_width;
						if (background_skin){
							TPLScrollBar_DrawSeparateSkin(self, in_dc, in_pane, background_skin, &rect, vertical);
						}else{
							TPLPlate_FillRect(in_pane, in_dc, &rect, track_color);
						}
					}
					if ((barwhole_rect.fWidth - start - length) > 0){
						TRect_SetXYWH(&rect, barwhole_rect.fX + start + length, barwhole_rect.fY,
									  barwhole_rect.fWidth - start - length, barwhole_rect.fHeight);
						rect.fX -= west_width;
						rect.fWidth += west_width;
						if (background_skin){
							TPLScrollBar_DrawSeparateSkin(self, in_dc, in_pane, background_skin, &rect, vertical);
						}else{
							TPLPlate_FillRect(in_pane, in_dc, &rect, track_color);
						}
					}
				}else{
					if (barwhole_rect.fWidth > 0){
						if (background_skin){
							TPLScrollBar_DrawSeparateSkin(self, in_dc, in_pane, background_skin, &barwhole_rect, vertical);
						}else{
							TPLPlate_FillRect(in_pane, in_dc, &barwhole_rect, track_color);
						}
					}
				}
				/* knob */
				if (knob_skin){
					TRect_SetXYWH(&knob_rect, barwhole_rect.fX + start, barwhole_rect.fY, length, width);
					TPLScrollBar_DrawSeparateSkin(self, in_dc, in_pane, knob_skin, &knob_rect, vertical);
				}
			}else{
				/* Background */
				if (barwhole_rect.fWidth > 0){
					if (background_skin){
						TPLScrollBar_DrawSeparateSkin(self, in_dc, in_pane, background_skin, &barwhole_rect, vertical);
					}else{
						TPLPlate_FillRect(in_pane, in_dc, &barwhole_rect, track_color);
					}
				}
				/* knob */
				if (knob_skin){
					TRect_SetXYWH(&knob_rect, barwhole_rect.fX + start, barwhole_rect.fY, length, width);
					TPLScrollBar_DrawSeparateSkin(self, in_dc, in_pane, knob_skin, &knob_rect, vertical);
				}
			}
		}else{
			/* Background */
			if (barwhole_rect.fWidth > 0){
				if (background_skin){
					TPLScrollBar_DrawSeparateSkin(self, in_dc, in_pane, background_skin, &barwhole_rect, vertical);
				}else{
					TPLPlate_FillRect(in_pane, in_dc, &barwhole_rect, track_color);
				}
			}
		}
	}
}

static void
TPLScrollBar_Draw3DBox(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane, TRect *in_r, TPLScrollBarContext *in_ctx)
{
	TRect rect;
	slim_int width, height;
	TColor face_color, light_color, highlight_color, shadow_color, darkshadow_color;

	width = in_r->fWidth;
	height = in_r->fHeight;
	
	if (width <= 0 || height <= 0){
		return;
	}

	face_color = in_ctx->fColors.fFaceColor;
	light_color = in_ctx->fColors.f3DLightColor;
	highlight_color = in_ctx->fColors.fHighLightColor;
	shadow_color = in_ctx->fColors.fShadowColor;
	darkshadow_color = in_ctx->fColors.fDarkShadowColor;

	if (TPLPlate_GetDisabled(self)){
		face_color = PLPlate_AdjustColor(face_color, PLSCROLLBAR_FACECOLOR_ADJUST);
		light_color = PLPlate_AdjustColor(light_color, PLSCROLLBAR_LIGHTCOLOR_ADJUST);
		highlight_color = PLPlate_AdjustColor(highlight_color, PLSCROLLBAR_HIGHLIGHTCOLOR_ADJUST);
		shadow_color = PLPlate_AdjustColor(shadow_color, PLSCROLLBAR_SHADOWCOLOR_ADJUST);
		darkshadow_color = PLPlate_AdjustColor(darkshadow_color, PLSCROLLBAR_DARKSHADOWCOLOR_ADJUST);
	}

	/* Face */
	TRect_SetRect(&rect, in_r);
	rect.fX += 2;
	rect.fY += 2;
	rect.fWidth = width - 2 - 2;
	rect.fHeight = height - 2 - 2;
	TPLPlate_FillRect(in_pane, in_dc, &rect, face_color);
	/* Top */
	TRect_SetRect(&rect, in_r);
	rect.fWidth = width - 1;
	rect.fHeight = 1;
	TPLPlate_FillRect(in_pane, in_dc, &rect, light_color);
	rect.fX += 1;
	rect.fY += 1;
	rect.fWidth -= 2;
	TPLPlate_FillRect(in_pane, in_dc, &rect, highlight_color);
	/* Left */
	TRect_SetRect(&rect, in_r);
	rect.fWidth = 1;
	rect.fHeight = height - 1;
	TPLPlate_FillRect(in_pane, in_dc, &rect, light_color);
	rect.fX += 1;
	rect.fY += 1;
	rect.fHeight -= 2;
	TPLPlate_FillRect(in_pane, in_dc, &rect, highlight_color);
	/* Right */
	TRect_SetRect(&rect, in_r);
	rect.fX += width - 2;
	rect.fY += 1;
	rect.fWidth = 1;
	rect.fHeight = height - 1 - 1;
	TPLPlate_FillRect(in_pane, in_dc, &rect, shadow_color);
	rect.fY -= 1;
	rect.fX += 1;
	rect.fHeight += 2;
	TPLPlate_FillRect(in_pane, in_dc, &rect, darkshadow_color);
	/* Bottom */
	TRect_SetRect(&rect, in_r);
	rect.fX += 1;
	rect.fY += height - 2;
	rect.fWidth = width - 1 - 1;
	rect.fHeight = 1;
	TPLPlate_FillRect(in_pane, in_dc, &rect, shadow_color);
	rect.fY += 1;
	rect.fX -= 1;
	rect.fWidth += 2;
	TPLPlate_FillRect(in_pane, in_dc, &rect, darkshadow_color);
}

static void	/* IE-scrollbar compatible style */
TPLScrollBar_DrawBuiltin(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TPLScrollBarContext *ctx;
	TRect barwhole_rect;
	TRect button1_rect;
	TRect button2_rect;
	TRect crossarea_rect;
	TRect rect;
	slim_int arrow_width, arrow_height;
	slim_int center_x, center_y;
	slim_int i, arrow_loop;
	slim_int start, length, width;
	slim_int x, y;
	TColor track_color, arrow_color;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_SCROLLBAR));

	ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
	width = ctx->fWidth;

	if (width < 1){
		TPLPlate_UnlocateContext(self);
		return;
	}

	TPLScrollBar_CalcScrollbarGeometries(self, &button1_rect, &button2_rect, &barwhole_rect, &crossarea_rect);

	track_color = ctx->fColors.fTrackColor;
	arrow_color = ctx->fColors.fArrowColor;

	if (TPLPlate_GetDisabled(self)){
		track_color = PLPlate_AdjustColor(track_color, PLSCROLLBAR_TRACKCOLOR_ADJUST);
		arrow_color = PLPlate_AdjustColor(arrow_color, PLSCROLLBAR_ARROWCOLOR_ADJUST);
	}

	if (SLIM_FLAG_CK(ctx, PLSCROLLBAR_FLAG_VERTICAL)) {
		if (SLIM_FLAG_CK(ctx, PLSCROLLBAR_FLAG_DOUBLE_BAR)) {
			/* fill space */
			TPLPlate_FillRect(in_pane, in_dc, &crossarea_rect, ctx->fColors.fBaseColor);
		}
		if (SLIM_FLAG_CK(ctx, PLSCROLLBAR_FLAG_SHOW_BUTTON)) {
			/* top */
			if (button1_rect.fHeight > 0){
				TPLScrollBar_Draw3DBox(self, in_dc, in_pane, &button1_rect, ctx);
				if (button1_rect.fHeight > (width / 2)){
					/* Top: Arrow */
					/*   _________
					 *  |    *    |
					 *  |   *X*   | <- centerY
					 *  |  *****  |
					 *   ---------
					 *  >--< 2px
					 */
					center_x = button1_rect.fX + button1_rect.fWidth / 2;
					center_y = button1_rect.fY + button1_rect.fHeight / 2;
					arrow_loop = (width - 4 + 1) / 2;	/*	4 == side spaces (2 + 2)px	*/
					x = center_x;
					y = center_y - (arrow_loop / 2);
					arrow_width = 1;
					for (i = 0; i < arrow_loop; i++){
						TRect_SetXYWH(&rect, x, y, arrow_width, 1);
						TPLPlate_FillRect(in_pane, in_dc, &rect, arrow_color);
						x -= 1;
						y += 1;
						arrow_width += 2;
					}
				}
			}
			/* Bottom */
			if (button2_rect.fHeight > 0){
				TPLScrollBar_Draw3DBox(self, in_dc, in_pane, &button2_rect, ctx);
				/* Bottom: Arrow */
				if (button2_rect.fHeight > (width / 2)){
					center_x = button2_rect.fX + button2_rect.fWidth / 2;
					center_y = button2_rect.fY + button2_rect.fHeight / 2;
					arrow_loop = (width - 4 + 1) / 2;
					x = center_x;
					y = center_y + (arrow_loop / 2);
					arrow_width = 1;
					for (i = 0; i < arrow_loop; i++){
						TRect_SetXYWH(&rect, x, y, arrow_width, 1);
						TPLPlate_FillRect(in_pane, in_dc, &rect, arrow_color);
						x -= 1;
						y -= 1;
						arrow_width += 2;
					}
				}
			}
		}
		/* Bar */
		if (TPLScrollBar_CalcKnobGeometries(self, barwhole_rect.fHeight, &start, &length)){
			TRect_SetXYWH(&rect, barwhole_rect.fX, barwhole_rect.fY + start, width, length);
			TPLScrollBar_Draw3DBox(self, in_dc, in_pane, &rect, ctx);
			/* Background */
			if (start > 0){
				TRect_SetXYWH(&rect, barwhole_rect.fX, barwhole_rect.fY, barwhole_rect.fWidth, start);
				TPLPlate_FillRect(in_pane, in_dc, &rect, track_color);
			}
			if ((barwhole_rect.fHeight - start - length) > 0){
				TRect_SetXYWH(&rect, barwhole_rect.fX, barwhole_rect.fY + start + length,
							  barwhole_rect.fWidth, barwhole_rect.fHeight - start - length);
				TPLPlate_FillRect(in_pane, in_dc, &rect, track_color);
			}
		}else{
			/* Background */
			if (barwhole_rect.fHeight > 0){
				TPLPlate_FillRect(in_pane, in_dc, &barwhole_rect, track_color);
			}
		}
	}else{					   /* horizontal */
		if (SLIM_FLAG_CK(ctx, PLSCROLLBAR_FLAG_SHOW_BUTTON)) {
			/* Left */
			if (button1_rect.fWidth > 0){
				TPLScrollBar_Draw3DBox(self, in_dc, in_pane, &button1_rect, ctx);
				if (button1_rect.fWidth > (width / 2)){
					/* Left: Arrow */
					center_x = button1_rect.fX + button1_rect.fWidth / 2;
					center_y = button1_rect.fY + button1_rect.fHeight / 2;
					arrow_loop = (width - 4 + 1) / 2;
					x = center_x - (arrow_loop / 2);
					y = center_y;
					arrow_height = 1;
					for (i = 0; i < arrow_loop; i++){
						TRect_SetXYWH(&rect, x, y, 1, arrow_height);
						TPLPlate_FillRect(in_pane, in_dc, &rect, arrow_color);
						x += 1;
						y -= 1;
						arrow_height += 2;
					}
				}
			}
			/* Right */
			if (button2_rect.fWidth > 0){
				TPLScrollBar_Draw3DBox(self, in_dc, in_pane, &button2_rect, ctx);
				if (button2_rect.fWidth > (width / 2)){
					/* Right: Arrow */
					center_x = button2_rect.fX + button2_rect.fWidth / 2;
					center_y = button2_rect.fY + button2_rect.fHeight / 2;
					arrow_loop = (width - 4 + 1) / 2;
					x = center_x + (arrow_loop / 2);
					y = center_y;
					arrow_height = 1;
					for (i = 0; i < arrow_loop; i++){
						TRect_SetXYWH(&rect, x, y, 1, arrow_height);
						TPLPlate_FillRect(in_pane, in_dc, &rect, arrow_color);
						x -= 1;
						y -= 1;
						arrow_height += 2;
					}
				}
			}
		}
		/* Bar */
		if (TPLScrollBar_CalcKnobGeometries(self, barwhole_rect.fWidth, &start, &length)){
			TRect_SetXYWH(&rect, barwhole_rect.fX + start, barwhole_rect.fY, length, width);
			TPLScrollBar_Draw3DBox(self, in_dc, in_pane, &rect, ctx);
			/* Background */
			if (start > 0){
				TRect_SetXYWH(&rect, barwhole_rect.fX, barwhole_rect.fY, start , barwhole_rect.fHeight);
				TPLPlate_FillRect(in_pane, in_dc, &rect, track_color);
			}
			if ((barwhole_rect.fWidth - start - length) > 0){
				TRect_SetXYWH(&rect, barwhole_rect.fX + start + length, barwhole_rect.fY,
							  barwhole_rect.fWidth - start - length, barwhole_rect.fHeight);
				TPLPlate_FillRect(in_pane, in_dc, &rect, track_color);
			}
		}else{
			/* Background */
			if (barwhole_rect.fWidth > 0){
				TPLPlate_FillRect(in_pane, in_dc, &barwhole_rect, track_color);
			}
		}
	}
	TPLPlate_UnlocateContext(self);
}

static void
TPLScrollBar_Draw(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_SCROLLBAR));

	switch (TPLScrollBar_GetDrawType(self)){
	case PWS_CONTROL_DRAWTYPE_BUILTIN:
		TPLScrollBar_DrawBuiltin(self, in_dc, in_pane);
		break;
	case PWS_CONTROL_DRAWTYPE_SKIN:
		TPLScrollBar_DrawSkin(self, in_dc, in_pane);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
}

static slim_bool
TPLScrollBar_OnMouseDown(TPLPlate self, TPLEvent *in_event)
{
	TPLScrollBarContext *ctx;
	TRect barwhole_rect;
	TRect bound_rect;
	TRect button1_rect;
	TRect button2_rect;
	TRect crossarea_rect;
	slim_bool do_scroll;
	slim_bool is_vertical;
	slim_bool knob_enabled;
	slim_bool ret;
	slim_int mouse_pos;
	slim_int scroll_position;
	slim_int barwhole, start, length;
	slim_int x, y;

	ret = slim_true;	
	ctx = TPLPlate_LockContext(self);
	TPLPlate_GetBoundRect(self, &bound_rect);
	x = in_event->u.Mouse.fX + bound_rect.fX;
	y = in_event->u.Mouse.fY + bound_rect.fY;
	is_vertical = SLIM_FLAG_CK(ctx, PLSCROLLBAR_FLAG_VERTICAL) ? slim_true : slim_false;
	TPLScrollBar_CalcScrollbarGeometries(self, &button1_rect, &button2_rect, &barwhole_rect, &crossarea_rect);

	PLSCROLLBAR_DP(("down:bound: fX:%d, fY:%d, fWidth:%d, fHeight:%d", bound_rect.fX, bound_rect.fY, bound_rect.fWidth, bound_rect.fHeight));
	PLSCROLLBAR_DP(("down:event: fX:%d, fY:%d", in_event->u.Mouse.fX, in_event->u.Mouse.fY));

	do_scroll = slim_true;
	scroll_position = ctx->fStart;
	if (TRect_IsPointIn(&button1_rect, x, y)){
		scroll_position -= ctx->fButtonDelta;
	}else if (TRect_IsPointIn(&button2_rect, x, y)){
		scroll_position += ctx->fButtonDelta;
	}else if (TRect_IsPointIn(&barwhole_rect, x, y)){
		/* in the bar area */
		if (is_vertical) {
			mouse_pos = in_event->u.Mouse.fY - button1_rect.fHeight;
			barwhole = barwhole_rect.fHeight;
		}else{
			mouse_pos = in_event->u.Mouse.fX - button1_rect.fWidth;
			barwhole = barwhole_rect.fWidth;
		}
		SLIM_ASSERT(barwhole >= 0);

		knob_enabled = TPLScrollBar_CalcKnobGeometries(self, barwhole, &start, &length);
		if (mouse_pos < start){ /* bar top */
			scroll_position -= ctx->fLength;
		}else if (mouse_pos >= (start + length)){ /* bar bottom */
			scroll_position += ctx->fLength;
		}else{					/* on the bar */
			if (knob_enabled){
				TPLScrollBar_SetDragging(self, slim_true);
				TPL_SetCapture(TPLPlate_GetPL(self), self);
				ctx->fKnobMouseOrigin = mouse_pos;
				ctx->fKnobMouseOriginPerDenom = ctx->fStart;
				PLSCROLLBAR_DP(("drag start: position:%d, start_denom:%d", mouse_pos, ctx->fStart));
			}
			do_scroll = slim_false;
		}
	}else{
		do_scroll = slim_false;
	}

	if (do_scroll){
		if (ctx->fScrollProc){
			ret = ctx->fScrollProc(self, ctx->fScrollProcAuxData, scroll_position);
		}
	}

	TPLPlate_UnlockContext(self);
	return ret;
}

static slim_bool
TPLScrollBar_OnMouseUp(TPLPlate self, TPLEvent *in_event)
{
	TPLScrollBar_SetDragging(self, slim_false);

	if (TPL_GetCapturing(TPLPlate_GetPL(self)) == self){
		TPL_ReleaseCapture(TPLPlate_GetPL(self));
	}
	return slim_true;
}

static slim_bool
TPLScrollBar_OnClick(TPLPlate self, TPLEvent *in_event)
{
	return slim_true;
}

static slim_bool
TPLScrollBar_OnMouseMove(TPLPlate self, TPLEvent *in_event)
{
	TPLScrollBarContext *ctx;
	TRect barwhole_rect;
	TRect bound_rect;
	TRect button1_rect;
	TRect button2_rect;
	TRect crossarea_rect;
	slim_bool is_vertical;
	slim_bool knob_enabled;
	slim_bool ret;
	slim_decimal_fixed_point dfp_delta;
	slim_decimal_fixed_point dfp_ratio;
	slim_int barwhole, start, length;
	slim_int delta;
	slim_int denom_pos;
	slim_int mouse_pos, mouse_delta;

	if (!TPLScrollBar_IsDragging(self)){
		return slim_false;
	}
	PLSCROLLBAR_DP(("move:event: fX:%d, fY:%d", in_event->u.Mouse.fX, in_event->u.Mouse.fY));

	ret = slim_true;
	TPLPlate_GetBoundRect(self, &bound_rect);
	TPLScrollBar_CalcScrollbarGeometries(self, &button1_rect, &button2_rect, &barwhole_rect, &crossarea_rect);

	ctx = TPLPlate_LockContext(self);
	is_vertical = SLIM_FLAG_CK(ctx, PLSCROLLBAR_FLAG_VERTICAL) ? slim_true : slim_false;

	if (is_vertical) {
		barwhole = bound_rect.fHeight - button1_rect.fHeight - button2_rect.fHeight;
		mouse_pos = in_event->u.Mouse.fY - button1_rect.fHeight;
	}else{
		barwhole = bound_rect.fWidth - button1_rect.fWidth - button2_rect.fWidth;
		mouse_pos = in_event->u.Mouse.fX - button1_rect.fWidth;
	}
	knob_enabled = TPLScrollBar_CalcKnobGeometries(self, barwhole, &start, &length);
	if (!knob_enabled){
		goto escape;
	}
	SLIM_ASSERT(barwhole > 0);
	SLIM_ASSERT(ctx->fDenom > 0);

	mouse_delta = mouse_pos - ctx->fKnobMouseOrigin;
	dfp_ratio = SLIM_DECIMAL_FIXED_POINT(ctx->fDenom, barwhole);
	dfp_delta = SLIM_DECIMAL_FIXED_POINT_IMUL(dfp_ratio, mouse_delta);
	delta = SLIM_DECIMAL_FIXED_POINT_INT(dfp_delta);
	denom_pos = ctx->fKnobMouseOriginPerDenom + delta;
	PLSCROLLBAR_DP(("move: mouse_pos:%d, denom_position:%d", mouse_pos, denom_pos));

	if (ctx->fScrollProc){
		ret = ctx->fScrollProc(self, ctx->fScrollProcAuxData, denom_pos);
	}

escape:
	TPLPlate_UnlockContext(self);
	return ret;
}

static slim_int
TPLScrollBar_GetDrawType(TPLPlate self)
{
	TPLScrollBarContext *ctx;
	slim_int type;

	ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
	type = ctx->fDrawType;
	TPLPlate_UnlocateContext(self);

	if (type == PWS_CONTROL_DRAWTYPE_DEFAULT){
		type = TPLClass_GetDrawType(TPLPlate_GetClass(self));
	}
	SLIM_ASSERT(type != PWS_CONTROL_DRAWTYPE_DEFAULT);
	return type;
}

void
TPLScrollBar_SetDrawType(TPLPlate self, slim_int in_drawtype)
{
	TPLScrollBarContext *ctx;

	ctx = (TPLScrollBarContext *)TPLPlate_LocateContext(self);
	ctx->fDrawType = in_drawtype;
	TPLPlate_UnlocateContext(self);
}

static void
TPLClassScrollBar_SetInterface(TPLClass *in_cls)
{
	TPLClassInterface interface;
	TPLClassInterface_Clear(&interface);
	interface.fInitializeProc = TPLScrollBar_Initialize;
	interface.fFinalizeProc = TPLScrollBar_Finalize;
	interface.fShowProc = TPLScrollBar_Show;
	interface.fDrawProc = TPLScrollBar_Draw;
	interface.fSetControlInfoProc = TPLScrollBar_SetControlInfo;
	interface.fSetControlValueProc = TPLScrollBar_SetControlValue;
	interface.fGetControlValueProc = TPLScrollBar_GetControlValue;
	interface.fHandleEventProc[PLATE_EVENT_MouseDown] = TPLScrollBar_OnMouseDown;
	interface.fHandleEventProc[PLATE_EVENT_MouseUp] = TPLScrollBar_OnMouseUp;
	interface.fHandleEventProc[PLATE_EVENT_MouseMove] = TPLScrollBar_OnMouseMove;
	interface.fHandleEventProc[PLATE_EVENT_Click] = TPLScrollBar_OnClick;
	TPLClass_SetInterface(in_cls, &interface);
}

#endif
