/*
	wave_skin_scrollbar.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/wave/skin.h>

/* macro */

/* type */
struct TScrollBarSkinContext_ {
	TWndClass fScrollbarClass;
	TWndClassHandle fScrollbarClassHandle;
};
typedef struct TScrollBarSkinContext_	TScrollBarSkinContext;

/* variable */

/* function */
#define TWave_ScrollBarSkinContext(self)	((TScrollBarSkinContext*)TWave_ClassContext((self), WAVE_CLASSCONTEXT_SKIN_SCROLLBAR))
#define TWave_SetScrollBarSkinContext(self, ctx)	TWave_SetClassContext((self), WAVE_CLASSCONTEXT_SKIN_SCROLLBAR, (slim_opaque)(ctx))

static void TScrollBar_ScrollDraw(TWnd self, TGraphics *in_g, slim_bool in_horizontal, TRect *in_r, slim_int in_hit, TScrollBarStyle *in_style);

/* class's window behavior function */
static slim_bool
TScrollBar_HandleCalcScrollRects(TWnd self, slim_bool in_horizontal, TRect *out_r, TRect *inout_contents, slim_int *out_result, TEvent *in_event)
{
	TScrollBarSkinContext *ctx;
	/* out_r should point to TRect[WAVE_SCROLLRECTS] or more */
	slim_int minpos, maxpos, scrollsize, shaftsize, knobminsize, hmin, hmax, vmin, vmax, rmin, rmax, denominator;
	slim_int flag, upsize, downsize;
	slim_bool showbtn;
	TScrollBarStyle *style;
	TRect r, contents, frame;
	TScrollBarSkin *skin;
	TWnd desktop;

	SLIM_ENTER(TScrollBar_HandleCalcScrollRects);

	ctx = TWave_ScrollBarSkinContext(TWnd_Wave(self));
	skin = (TScrollBarSkin *)ctx->fScrollbarClass.fClassMode;
	if (!skin)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fScrollbarClass, self, in_event);

	desktop = TWnd_DesktopWnd(self);
	*out_result = 0;
	TWnd_ContentRectX(self, &contents, desktop);
	TWnd_FrameRectX(self, &frame, desktop);
	style = &TWnd_Style(self)->fScroll;
	scrollsize = style->fScrollSize;
	flag = TWnd_Flag(self);
	if (flag & WAVE_WNDFLAG_NOHSCROLL)
		flag &= ~WAVE_WNDFLAG_HSCROLL;
	if (flag & WAVE_WNDFLAG_NOVSCROLL)
		flag &= ~WAVE_WNDFLAG_VSCROLL;

	/* need content rect? */
	if (inout_contents) {
		if (flag & WAVE_WNDFLAG_HSCROLL) {
			inout_contents->fHeight -=  scrollsize;
			if (flag & WAVE_WNDFLAG_HSCROLL_ALIGNOTHERSIDE)
				inout_contents->fY += scrollsize;
		}
		if (flag & WAVE_WNDFLAG_VSCROLL) {
			inout_contents->fWidth -=  scrollsize;
			if (flag & WAVE_WNDFLAG_VSCROLL_ALIGNOTHERSIDE)
				inout_contents->fX += scrollsize;
		}
	}

	if (scrollsize == 0 ||
			(in_horizontal && (flag & WAVE_WNDFLAG_HSCROLL) == 0) ||
			(!in_horizontal && (flag & WAVE_WNDFLAG_VSCROLL) == 0)) {
		return slim_true;
	}

	showbtn = style->fScrollShowButton;
	knobminsize = style->fScrollKnobMinSize;
	SLIM_ASSERT(scrollsize == 0 || scrollsize >= 3);
	SLIM_ASSERT(knobminsize >= 4);
	if (in_horizontal) {
		slim_int y;
		TWnd_ScrollPosWithDenom(self, slim_true, &hmin, &hmax, &denominator);
		y = (flag & WAVE_WNDFLAG_HSCROLL_ALIGNOTHERSIDE) ? 0 : contents.fHeight;
		TRect_SetXYWH(&r, 0, y, contents.fWidth, scrollsize);
		shaftsize = contents.fWidth;
		minpos = hmin;
		maxpos = hmax;
		upsize = scrollsize;
		downsize = scrollsize;
	} else {
		slim_int x;
		TWnd_ScrollPosWithDenom(self, slim_false, &vmin, &vmax, &denominator);
		x = (flag & WAVE_WNDFLAG_VSCROLL_ALIGNOTHERSIDE) ? 0 : contents.fWidth;
		TRect_SetXYWH(&r, x, 0, scrollsize, contents.fHeight);
		shaftsize = contents.fHeight;
		upsize = scrollsize;
		downsize = scrollsize;
		minpos = vmin;
		maxpos = vmax;
	}
	if (in_horizontal) {
		if (flag & WAVE_WNDFLAG_HSCROLL_ALIGNOTHERSIDE) {
			TRect_Offset(&r, contents.fX - frame.fX, contents.fY - frame.fY - scrollsize);
		} else {
			TRect_Offset(&r, contents.fX - frame.fX, contents.fY - frame.fY);
		}
	} else {
		if (flag & WAVE_WNDFLAG_VSCROLL_ALIGNOTHERSIDE) {
			TRect_Offset(&r, contents.fX - frame.fX - scrollsize, contents.fY - frame.fY);
		} else {
			TRect_Offset(&r, contents.fX - frame.fX, contents.fY - frame.fY);
		}
	}

	if (showbtn) {
		slim_int btnsize;
		if (shaftsize < upsize + downsize) {
			btnsize = shaftsize / 2;
			if (btnsize < 4) {
				btnsize = 0;
			}
			downsize = upsize = btnsize;
		}
		shaftsize -= upsize + downsize;
	} else {
		upsize = downsize = 0;
	}
	if (shaftsize < knobminsize + 2) {
		vmin = 0;
		vmax = 0;
		rmin = 0;
		rmax = 0;
	} else {
		rmin = Wnd_ScrollRatio(shaftsize, minpos, denominator);
		rmax = rmin + Wnd_ScrollRatio(shaftsize, (maxpos - minpos), denominator);
		if (maxpos == 0 && minpos == 0) {
			vmin = vmax = 0;
		} else
		if (rmax - rmin < knobminsize) {
			vmin = SLIM_MIN(rmin, shaftsize - knobminsize);
			vmax = vmin + knobminsize;
		} else {
			vmin = rmin;
			vmax = rmax;
		}
	}
	TRect_SetRect(&out_r[WAVE_SCROLLRECT_BAR], &r);
	if (in_horizontal) {
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_LESSBUTTON], r.fX, r.fY, upsize, r.fHeight);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_MOREBUTTON], r.fX + upsize + shaftsize, r.fY, downsize, r.fHeight);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_SHAFT], r.fX + upsize, r.fY, shaftsize, r.fHeight);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_LESSSHAFT], r.fX + upsize, r.fY, vmin, r.fHeight);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_MORESHAFT], r.fX + upsize + vmax, r.fY, shaftsize - vmax, r.fHeight);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_VIRTUALKNOB], r.fX + upsize + vmin, r.fY, vmax - vmin, r.fHeight);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_REALKNOB], r.fX + upsize + rmin, r.fY, rmax - rmin, r.fHeight);
	} else {
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_LESSBUTTON], r.fX, r.fY, r.fWidth, upsize);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_MOREBUTTON], r.fX, r.fY + upsize + shaftsize, r.fWidth, downsize);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_SHAFT], r.fX, r.fY + upsize, r.fWidth, shaftsize);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_LESSSHAFT], r.fX, r.fY + upsize, r.fWidth, vmin);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_MORESHAFT], r.fX, r.fY + upsize + vmax, r.fWidth, shaftsize - vmax);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_VIRTUALKNOB], r.fX, r.fY + upsize + vmin, r.fWidth, vmax - vmin);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_REALKNOB], r.fX, r.fY + upsize + rmin, r.fWidth, rmax - rmin);
	}

	*out_result = 1;
	return slim_true;
}

static slim_bool
TScrollBar_HandleScrollPaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TScrollBarSkinContext *ctx;
	slim_int flag, hit, x, y, size;
	TRect r, ra[WAVE_SCROLLRECTS];
	TScrollBarStyle *style;
	TScrollBarSkin *skin;

	SLIM_ENTER(TScrollBar_HandleScrollPaint);

	ctx = TWave_ScrollBarSkinContext(TWnd_Wave(self));
	skin = (TScrollBarSkin *)ctx->fScrollbarClass.fClassMode;
	if (!skin)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fScrollbarClass, self, in_event);

	flag = 0;
	style = &TWnd_Style(self)->fScroll;
	hit = TWnd_ScrollHit(self);
	if (TWnd_ScrollBarRects(self, slim_true, slim_false, &ra[0])) {
		TWnd_OrFlag(self, WAVE_WNDFLAG_HSCROLL);
		flag |= WAVE_WNDFLAG_HSCROLL;
		TScrollBar_ScrollDraw(self, in_g, slim_true, &ra[0], hit, style);
	}
	if (TWnd_ScrollBarRects(self, slim_false, slim_false, &ra[0])) {
		TWnd_OrFlag(self, WAVE_WNDFLAG_VSCROLL);
		flag |= WAVE_WNDFLAG_VSCROLL;
		TScrollBar_ScrollDraw(self, in_g, slim_false, &ra[0], hit, style);
	}
	if (flag == (WAVE_WNDFLAG_VSCROLL | WAVE_WNDFLAG_HSCROLL)) {
		size = style->fScrollSize;
		x = ra[WAVE_SCROLLRECT_BAR].fX;
		if (flag & WAVE_WNDFLAG_HSCROLL_ALIGNOTHERSIDE) {
			y = ra[WAVE_SCROLLRECT_BAR].fY - size;
		} else {
			y = ra[WAVE_SCROLLRECT_BAR].fY + ra[WAVE_SCROLLRECT_BAR].fHeight;
		}
		/* draw cross area. */
		TRect_SetXYWH(&r, x, y, size, size);
		skin_draw_part(in_g, &r, &skin->fSpacer);
	}
	return slim_true;
}


static void
TScrollBar_ScrollDrawButton(TWnd self, TGraphics *in_g, TRect *in_r, slim_int in_type, slim_bool in_dim, slim_bool in_on, TScrollBarStyle *in_style)
{
	TScrollBarSkinContext *ctx;
	TSkinPart *parts;
	TScrollBarSkin *skin;

	SLIM_ENTER(TScrollBar_ScrollDrawButton);

	ctx = TWave_ScrollBarSkinContext(TWnd_Wave(self));
	skin = (TScrollBarSkin *)ctx->fScrollbarClass.fClassMode;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	parts = slim_nil;
#endif
	switch (in_type) {
	case WAVE_SCROLLBUTTON_UP:
		if (in_dim) {
			parts = &skin->fVUp[SKIN_PART_DISABLED];
		} else if (in_on) {
			parts = &skin->fVUp[SKIN_PART_HIT];
		} else {
			parts = &skin->fVUp[SKIN_PART_NORMAL];
		}
		break;
	case WAVE_SCROLLBUTTON_DOWN:
		if (in_dim) {
			parts = &skin->fVDown[SKIN_PART_DISABLED];
		} else if (in_on) {
			parts = &skin->fVDown[SKIN_PART_HIT];
		} else {
			parts = &skin->fVDown[SKIN_PART_NORMAL];
		}
		break;
	case WAVE_SCROLLBUTTON_LEFT:
		if (in_dim) {
			parts = &skin->fHUp[SKIN_PART_DISABLED];
		} else if (in_on) {
			parts = &skin->fHUp[SKIN_PART_HIT];
		} else {
			parts = &skin->fHUp[SKIN_PART_NORMAL];
		}
		break;
	case WAVE_SCROLLBUTTON_RIGHT:
		if (in_dim) {
			parts = &skin->fHDown[SKIN_PART_DISABLED];
		} else if (in_on) {
			parts = &skin->fHDown[SKIN_PART_HIT];
		} else {
			parts = &skin->fHDown[SKIN_PART_NORMAL];
		}
		break;
	}
	skin_draw_part(in_g, in_r, parts);
}

static void
TScrollBar_ScrollDraw(TWnd self, TGraphics *in_g, slim_bool in_horizontal, TRect *in_r, slim_int in_hit, TScrollBarStyle *in_style)
{
	TScrollBarSkinContext *ctx;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_int shaftsize, lshaftsize, mshaftsize, rknobsize, vknobsize, lbtntype, mbtntype;
	slim_bool btndim, lbtnhit, mbtnhit, lshafthit, mshafthit, upsize, downsize;
#else
	slim_int shaftsize, rknobsize, vknobsize, lbtntype, mbtntype;
	slim_bool btndim, lbtnhit, mbtnhit, upsize, downsize;
#endif
	TRect r;
	TScrollBarSkin *skin;

	SLIM_ENTER(Wnd_ScrollDraw);

	ctx = TWave_ScrollBarSkinContext(TWnd_Wave(self));
	skin = (TScrollBarSkin *)ctx->fScrollbarClass.fClassMode;
	TRect_SetRect(&r, &in_r[WAVE_SCROLLRECT_BAR]);
	if (in_horizontal) {
		r.fHeight = 1;
		shaftsize = in_r[WAVE_SCROLLRECT_SHAFT].fWidth;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		lshaftsize = in_r[WAVE_SCROLLRECT_LESSSHAFT].fWidth;
		mshaftsize = in_r[WAVE_SCROLLRECT_MORESHAFT].fWidth;
#endif
		rknobsize = in_r[WAVE_SCROLLRECT_REALKNOB].fWidth;
		vknobsize = in_r[WAVE_SCROLLRECT_VIRTUALKNOB].fWidth;
		lbtntype = WAVE_SCROLLBUTTON_LEFT;
		mbtntype = WAVE_SCROLLBUTTON_RIGHT;
		upsize = in_r[WAVE_SCROLLRECT_LESSBUTTON].fWidth;
		downsize = in_r[WAVE_SCROLLRECT_MOREBUTTON].fWidth;
	} else {
		r.fWidth = 1;
		shaftsize = in_r[WAVE_SCROLLRECT_SHAFT].fHeight;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		lshaftsize = in_r[WAVE_SCROLLRECT_LESSSHAFT].fHeight;
		mshaftsize = in_r[WAVE_SCROLLRECT_MORESHAFT].fHeight;
#endif
		rknobsize = in_r[WAVE_SCROLLRECT_REALKNOB].fHeight;
		vknobsize = in_r[WAVE_SCROLLRECT_VIRTUALKNOB].fHeight;
		lbtntype = WAVE_SCROLLBUTTON_UP;
		mbtntype = WAVE_SCROLLBUTTON_DOWN;
		upsize = in_r[WAVE_SCROLLRECT_LESSBUTTON].fHeight;
		downsize = in_r[WAVE_SCROLLRECT_MOREBUTTON].fHeight;
	}
	if (((in_hit & WAVE_SCROLLHIT_HORIZONTAL) != 0 && in_horizontal) ||
			((in_hit & WAVE_SCROLLHIT_VERTICAL) != 0 && !in_horizontal)) {
		lbtnhit = ((in_hit & WAVE_SCROLLHIT_LESSLINE) != 0) ? slim_true : slim_false;
		mbtnhit = ((in_hit & WAVE_SCROLLHIT_MORELINE) != 0) ? slim_true : slim_false;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		lshafthit = ((in_hit & WAVE_SCROLLHIT_LESSPAGE) != 0) ? slim_true : slim_false;
		mshafthit = ((in_hit & WAVE_SCROLLHIT_MOREPAGE) != 0) ? slim_true : slim_false;
#endif
	} else {
		lbtnhit = slim_false;
		mbtnhit = slim_false;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
		lshafthit = slim_false;
		mshafthit = slim_false;
#endif
	}

	/* draw shaft & knob */
	if (in_horizontal) {
		skin_draw_part(in_g, &in_r[WAVE_SCROLLRECT_SHAFT], &skin->fHBar);
		if (vknobsize > 0)
			skin_draw_part(in_g, &in_r[WAVE_SCROLLRECT_VIRTUALKNOB], &skin->fHKnob);
	} else {
		skin_draw_part(in_g, &in_r[WAVE_SCROLLRECT_SHAFT], &skin->fVBar);
		if (vknobsize > 0)
			skin_draw_part(in_g, &in_r[WAVE_SCROLLRECT_VIRTUALKNOB], &skin->fVKnob);
	}

	btndim = slim_false;
	if (vknobsize ==0 || (in_style->fScrollAutoHideKnob && shaftsize == rknobsize))
		btndim = slim_true;
	/* draw button */
	if (in_style->fScrollShowButton && upsize > 0)
		TScrollBar_ScrollDrawButton(self, in_g, &in_r[WAVE_SCROLLRECT_LESSBUTTON], lbtntype, btndim, lbtnhit, in_style);
	if (in_style->fScrollShowButton && downsize > 0)
		TScrollBar_ScrollDrawButton(self, in_g, &in_r[WAVE_SCROLLRECT_MOREBUTTON], mbtntype, btndim, mbtnhit, in_style);
}


SLIM_PRIVATE slim_bool
TScrollBar_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TScrollBar_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLPAINT, in_event, TScrollBar_HandleScrollPaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_CALCSCROLLRECTS, in_event, TScrollBar_HandleCalcScrollRects);
	default:
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &TWave_ScrollBarSkinContext(TWnd_Wave(self))->fScrollbarClass, self, in_event);
	}
}

/* API */
TWndClass *
SkinScrollBar_RegisterClass(TWave *in_wave, TSkinResource in_skinid, TStyleResource in_styleid)
{
	TScrollBarSkinContext *ctx;
	TWndClassHandle base, self;
	slim_int sz;
	TScrollBarStyle *style, *gstyle;
	TScrollBarSkin *skin;

	SLIM_ENTER(SkinScrollBar_RegisterClass);

	ctx = slim_memory_alloc(sizeof(TScrollBarSkinContext));
	if (!ctx){
		return slim_nil;
	}
	ctx->fScrollbarClass.fClassMode = slim_nil;
	ctx->fScrollbarClass.fClassStyle = slim_nil;
	base = TWave_WndClass_LookupByClassPointer(in_wave, WAVE_WNDCLASS_GENERIC(in_wave));

	gstyle = &TWave_GUIStyle_SystemStyle(in_wave)->fScroll;
	skin = slim_nil;
	style = (TScrollBarStyle *)GetStyle(in_styleid, &sz);

	if (!style) {
		slim_memory_free(ctx);
		return slim_nil;
	}

	if (sz != sizeof(TScrollBarStyle)) {
		DeleteStyle((slim_opaque)style);
		slim_memory_free(ctx);
		return slim_nil;
	}

	/* fScrollRepeatXxx must not change. This member looks like TScrollBarMode. */
	style->fScrollRepeatDelay = gstyle->fScrollRepeatDelay;
	style->fScrollRepeatInitialDelay = gstyle->fScrollRepeatInitialDelay;
	
	/* setup style */
	slim_memcpy(gstyle, style, sizeof (TScrollBarStyle));

	/* apply skin */
	skin = (TScrollBarSkin *)skin_load_parts(in_skinid, &sz);	
	if (skin == slim_nil || sz != sizeof(TScrollBarSkin)) {
		DeleteStyle((slim_opaque)style);
		slim_memory_free(ctx);
#ifdef CONFIG_USE_COVERITY_FIX_RESOURCE_LEAK_15725
		if (skin != slim_nil)
		{
			skin_dispose_parts(sz, (TSkinPart *)skin);
		}
#endif
		return slim_nil;
	}

	self = TWave_WndClass_RegisterOverride(in_wave, &ctx->fScrollbarClass, base,
								TScrollBar_WndBehaviorProc);
	ctx->fScrollbarClass.fClassStyle = (slim_opaque)style;
	ctx->fScrollbarClass.fClassMode = (slim_opaque)skin;
	TWave_WndClass_SetClassName(in_wave, self, SLIM_T("SkinGeneric"));
	ctx->fScrollbarClassHandle = self;

	TWave_SetScrollBarSkinContext(in_wave, ctx);

	return &ctx->fScrollbarClass;
}

void
SkinScrollBar_UnregisterClass(TWave *in_wave)
{
	TScrollBarSkinContext *ctx;
	slim_opaque p;

	ctx = TWave_ScrollBarSkinContext(in_wave);
	if (ctx){
		TWave_WndClass_UnregisterOverride(in_wave, &ctx->fScrollbarClass);
		p = ctx->fScrollbarClass.fClassStyle;
		if (p){
			DeleteStyle(p);
		}
		p = ctx->fScrollbarClass.fClassMode;
		if (p){
			skin_dispose_parts(sizeof(TScrollBarSkin), (TSkinPart *)p);
		}
		slim_memory_free(ctx);
		TWave_SetScrollBarSkinContext(in_wave, slim_nil);
	}
}

void
SkinScrollBar_ApplyStyle(TWave *in_wave, TStyleResource in_styleid)
{
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TWndClassHandle base;
#endif
	slim_int sz;
	TGUIStyle *ostyle;
	TScrollBarStyle *style;

	SLIM_ENTER(SkinScrollBar_ApplyStyle);

#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	base = TWave_WndClass_LookupByClassPointer(in_wave, WAVE_WNDCLASS_GENERIC(in_wave));
#else
	TWave_WndClass_LookupByClassPointer(in_wave, WAVE_WNDCLASS_GENERIC(in_wave));
#endif
	ostyle = TWave_GUIStyle_SystemStyle(in_wave);

	style = (TScrollBarStyle *)GetStyle(in_styleid, &sz);
	if (style) {
		style->fScrollRepeatDelay = ostyle->fScroll.fScrollRepeatDelay;
		style->fScrollRepeatInitialDelay = ostyle->fScroll.fScrollRepeatInitialDelay;
		slim_memcpy(&ostyle->fScroll, style, sizeof(*style));
		DeleteStyle((slim_opaque)style);
	}
	return;
}

slim_bool
SkinScrollBar_UpdateClassSkin(TWave *in_wave, TSkinResource in_skinid, TStyleResource in_styleid)
{
	TScrollBarSkinContext *ctx;
	TScrollBarStyle *style, *gstyle;
	TScrollBarSkin *skin;
	slim_opaque p;
	slim_int sz;

	ctx = TWave_ScrollBarSkinContext(in_wave);
	style = (TScrollBarStyle *)GetStyle(in_styleid, &sz);
	if (style == slim_nil){
		return slim_false;
	}
	skin = (TScrollBarSkin *)skin_load_parts(in_skinid, &sz);	
	if (skin == slim_nil || sz != sizeof(TScrollBarSkin)) {
		DeleteStyle((slim_opaque)style);
#ifdef CONFIG_USE_COVERITY_FIX_RESOURCE_LEAK_15726
		if (skin != slim_nil)
		{
			skin_dispose_parts(sz, (TSkinPart *)skin);
		}
#endif
		return slim_false;
	}

	p = ctx->fScrollbarClass.fClassStyle;
	if (p)
		DeleteStyle(p);
	p = ctx->fScrollbarClass.fClassMode;
	if (p)
		skin_dispose_parts(sizeof(TScrollBarSkin), (TSkinPart *)p);

	gstyle = &TWave_GUIStyle_SystemStyle(in_wave)->fScroll;

	style->fScrollRepeatDelay = gstyle->fScrollRepeatDelay;
	style->fScrollRepeatInitialDelay = gstyle->fScrollRepeatInitialDelay;
	
	/* setup style */
	slim_memcpy(gstyle, style, sizeof (TScrollBarStyle));

	/* apply skin */
	ctx->fScrollbarClass.fClassStyle = (slim_opaque)style;
	ctx->fScrollbarClass.fClassMode = (slim_opaque)skin;

	return slim_true;
}

