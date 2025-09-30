/*
	wave_wndclass.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>

/* variable */


static void TGenericWnd_ScrollDraw(TWnd self, TGraphics *in_g, slim_bool in_horizontal, TRect *in_r, slim_int in_hit, TScrollBarStyle *in_style);

/* event handler function */

static slim_bool
TGenericWnd_HandleInitialize(TWnd self, slim_opaque in_auxarg, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleInitialize);
	return slim_true;
}

static slim_bool
TGenericWnd_HandleFinalize(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleFinalize);
	return slim_true;
}

static slim_bool
TGenericWnd_HandleCalcContentRect(TWnd self, TRect *in_frame, TRect *out_content, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleCalcContentRect);
	TRect_SetRect(out_content, in_frame);
	return slim_true;
}

static slim_bool
TGenericWnd_HandleActivate(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleActivate);
	return slim_true;
}

static slim_bool
TGenericWnd_HandleDeactivate(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleDeactivate);
	return slim_true;
}

static slim_bool
TGenericWnd_HandleFrameActivate(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleFrameActivate);
	return slim_true;
}

static slim_bool
TGenericWnd_HandleFrameDeactivate(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleFrameDeactivate);
	return slim_true;
}

static slim_bool
TGenericWnd_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandlePaint);
	return slim_true;
}

static slim_bool
TGenericWnd_HandleFramePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleFramePaint);
	TWnd_ScrollDraw(self, in_g);
	TWnd_BorderDraw(self, in_g);
	return slim_true;
}

static slim_bool
TGenericWnd_HandleFrameMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleFrameMouseDown);
	if (!TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event))
		return slim_false;
	if (TWnd_BorderFrameMouseDown(self, in_x, in_y))
		return slim_true;
	return TWnd_ScrollFrameMouseDown(self, in_x, in_y);
}

static slim_bool
TGenericWnd_HandleFrameMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleFrameMouseUp);
	if (TWnd_BorderFrameMouseUp(self, in_x, in_y))
		return slim_true;
	return TWnd_ScrollFrameMouseUp(self, in_x, in_y);
}

static slim_bool
TGenericWnd_HandleFrameMouseMove(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleFrameMouseMove);
	if (TWnd_BorderFrameMouseMove(self, in_x, in_y))
		return slim_true;
	return TWnd_ScrollFrameMouseMove(self, in_x, in_y);
}

static slim_bool
TGenericWnd_HandleMouseWheel(TWnd self, slim_int in_x, slim_int in_y, slim_int in_delta, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleMouseWheel);

	return TWnd_ScrollMouseWheel(self, in_x, in_y, in_delta);
}

static slim_bool
TGenericWnd_HandleBeginDialog(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleBeginDialog);
	return slim_true;
}

static slim_bool
TGenericWnd_HandleLostFocus(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleLostFocus);
	TWnd_ScrollCancelMode(self);
	return slim_false;
}

static slim_bool
TGenericWnd_HandleCalcScrollRects(TWnd self, slim_bool in_horizontal, TRect *out_r, TRect *inout_contents, slim_int *out_result, TEvent *in_event)
{
	/* out_r should point to TRect[WAVE_SCROLLRECTS] or more */
	slim_int minpos, maxpos, scrollsize, btnsize, shaftsize, knobminsize, hmin, hmax, vmin, vmax, rmin, rmax, denominator;
	slim_int flag;
	slim_bool showbtn;
	TScrollBarStyle *style;
	TRect r, contents, frame;

	SLIM_ENTER(TGenericWnd_HandleCalcScrollRects);

	*out_result = 0;
	TWnd_ContentRectX(self, &contents, TWnd_DesktopWnd(self));
	TWnd_FrameRectX(self, &frame, TWnd_DesktopWnd(self));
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
	SLIM_ASSERT(scrollsize == 0 || scrollsize >= 5);
	SLIM_ASSERT(knobminsize >= 4);
	if (in_horizontal) {
		slim_int y;
		TWnd_ScrollPosWithDenom(self, slim_true, &hmin, &hmax, &denominator);
		y = (flag & WAVE_WNDFLAG_HSCROLL_ALIGNOTHERSIDE) ? 0 : contents.fHeight;
		TRect_SetXYWH(&r, 0, y, contents.fWidth, scrollsize);
		shaftsize = contents.fWidth;
		minpos = hmin;
		maxpos = hmax;
	} else {
		slim_int x;
		TWnd_ScrollPosWithDenom(self, slim_false, &vmin, &vmax, &denominator);
		x = (flag & WAVE_WNDFLAG_VSCROLL_ALIGNOTHERSIDE) ? 0 : contents.fWidth;
		TRect_SetXYWH(&r, x, 0, scrollsize, contents.fHeight);
		shaftsize = contents.fHeight;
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
		scrollsize -= 1;
		if (shaftsize < scrollsize * 2) {
			btnsize = shaftsize / 2;
			if (btnsize < 4) {
				btnsize = 0;
			}
		} else {
			btnsize = scrollsize;
		}
		shaftsize -= btnsize * 2;
	} else {
		btnsize = 0;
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
			vmin = SLIM_MIN( rmin, shaftsize - knobminsize);
			vmax = vmin + knobminsize;
		} else {
			vmin = rmin;
			vmax = rmax;
		}
	}
	TRect_SetRect(&out_r[WAVE_SCROLLRECT_BAR], &r);
	if (in_horizontal) {
		TRect_Offset(&r, 0, 1);
		TRect_Inflate(&r, 0, -1);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_LESSBUTTON], r.fX, r.fY, btnsize, r.fHeight);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_MOREBUTTON], r.fX + btnsize + shaftsize, r.fY, btnsize, r.fHeight);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_SHAFT], r.fX + btnsize, r.fY, shaftsize, r.fHeight);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_LESSSHAFT], r.fX + btnsize, r.fY, vmin, r.fHeight);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_MORESHAFT], r.fX + btnsize + vmax, r.fY, shaftsize - vmax, r.fHeight);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_VIRTUALKNOB], r.fX + btnsize + vmin, r.fY, vmax - vmin, r.fHeight);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_REALKNOB], r.fX + btnsize + rmin, r.fY, rmax - rmin, r.fHeight);
	} else {
		TRect_Offset(&r, 1, 0);
		TRect_Inflate(&r, -1, 0);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_LESSBUTTON], r.fX, r.fY, r.fWidth, btnsize);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_MOREBUTTON], r.fX, r.fY + btnsize + shaftsize, r.fWidth, btnsize);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_SHAFT], r.fX, r.fY + btnsize, r.fWidth, shaftsize);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_LESSSHAFT], r.fX, r.fY + btnsize, r.fWidth, vmin);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_MORESHAFT], r.fX, r.fY + btnsize + vmax, r.fWidth, shaftsize - vmax);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_VIRTUALKNOB], r.fX, r.fY + btnsize + vmin, r.fWidth, vmax - vmin);
		TRect_SetXYWH(&out_r[WAVE_SCROLLRECT_REALKNOB], r.fX, r.fY + btnsize + rmin, r.fWidth, rmax - rmin);
	}

	*out_result = 1;
	return slim_true;
}

static slim_bool
TGenericWnd_HandleScrollPaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	slim_int flag, hit, x, y, size;
	TRect r, ra[WAVE_SCROLLRECTS];
	TScrollBarStyle *style;

	SLIM_ENTER(TGenericWnd_HandleScrollPaint);

	flag = 0;
	style = &TWnd_Style(self)->fScroll;
	hit = TWnd_ScrollHit(self);
	if (TWnd_ScrollBarRects(self, slim_true, slim_false, &ra[0])) {
		TWnd_OrFlag(self, WAVE_WNDFLAG_HSCROLL);
		flag |= WAVE_WNDFLAG_HSCROLL;
		TGenericWnd_ScrollDraw(self, in_g, slim_true, &ra[0], hit, style);
	}
	if (TWnd_ScrollBarRects(self, slim_false, slim_false, &ra[0])) {
		TWnd_OrFlag(self, WAVE_WNDFLAG_VSCROLL);
		flag |= WAVE_WNDFLAG_VSCROLL;
		TGenericWnd_ScrollDraw(self, in_g, slim_false, &ra[0], hit, style);
	}
	if (flag == (WAVE_WNDFLAG_VSCROLL | WAVE_WNDFLAG_HSCROLL)) {
		size = style->fScrollSize;
		x = ra[WAVE_SCROLLRECT_BAR].fX;
		if (TWnd_Flag(self) & WAVE_WNDFLAG_HSCROLL_ALIGNOTHERSIDE) {
			y = ra[WAVE_SCROLLRECT_BAR].fY - size;
		} else {
			y = ra[WAVE_SCROLLRECT_BAR].fY + ra[WAVE_SCROLLRECT_BAR].fHeight;
		}
		/* draw separator(horizontal & vertical). */
		TGraphics_SetColor(in_g, style->fScrollSeparatorColor);
		TRect_SetXYWH(&r, x, y, size, style->fSeparatorWidth);
		TGraphics_FillRect(in_g, &r);
		TRect_SetXYWH(&r, x, y + style->fSeparatorWidth, style->fSeparatorWidth, size - style->fSeparatorWidth);
		TGraphics_FillRect(in_g, &r);
		/* draw cross area. */
		TRect_SetXYWH(&r, x, y, size, size);
		TGraphics_SetColor(in_g, style->fScrollCrossAreaColor);
		TRect_InsetEdges(&r, style->fSeparatorWidth, 0, 0, style->fSeparatorWidth);
		TGraphics_FillRect(in_g, &r);
	}
	return slim_true;
}


static void
TGenericWnd_ScrollDrawButton(TWnd self, TGraphics *in_g, TRect *in_r, slim_int in_type, slim_bool in_dim, slim_bool in_on, TScrollBarStyle *in_style)
{
	TRect r;
	slim_int n, x, y, dx, dy, dw, dh;

	SLIM_ENTER(TGenericWnd_ScrollDrawButton);

	TRect_SetRect(&r, in_r);
	TGraphics_SetColor(in_g, in_style->fScrollButtonColor);
	TGraphics_Frame3DRect(in_g, &r, !in_on, in_style->fButtonBorder);
	TRect_Inset(&r, in_style->fButtonBorder, in_style->fButtonBorder);
	TGraphics_FillRect(in_g, &r);
	n = SLIM_MIN(r.fWidth, r.fHeight) * 2 / 5;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	x = 0;
	y = 0;
	dx = 0;
	dy = 0;
	dw = 0;
	dh = 0;
#endif
	switch (in_type) {
	case WAVE_SCROLLBUTTON_UP:
		x = r.fWidth / 2;
		y = (r.fHeight - n) / 2;
		dx = -1;
		dy = 1;
		dw = 2;
		dh = 0;
		break;
	case WAVE_SCROLLBUTTON_DOWN:
		x = r.fWidth / 2;
		y = (r.fHeight - n) / 2 + n;
		dx = -1;
		dy = -1;
		dw = 2;
		dh = 0;
		break;
	case WAVE_SCROLLBUTTON_LEFT:
		x = (r.fWidth - n) / 2;
		y = r.fHeight / 2 ;
		dx = 1;
		dy = -1;
		dw = 0;
		dh = 2;
		break;
	case WAVE_SCROLLBUTTON_RIGHT:
		x = (r.fWidth - n) / 2 + n;
		y = r.fHeight / 2;
		dx = -1;
		dy = -1;
		dw = 0;
		dh = 2;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	x += r.fX;
	y += r.fY;
	if (in_on) {
		x++;
		y++;
	}
	TRect_SetXYWH(&r, x, y, 1, 1);
	TGraphics_SetColor(in_g, in_dim ? in_style->fScrollDimArrowColor : in_style->fScrollArrowColor);
	while (n-- > 0) {
		TGraphics_FillRect(in_g, &r);
		TRect_Offset(&r, dx, dy);
		TRect_Inflate(&r, dw, dh);
	}
}

static void
TGenericWnd_ScrollDraw(TWnd self, TGraphics *in_g, slim_bool in_horizontal, TRect *in_r, slim_int in_hit, TScrollBarStyle *in_style)
{
	slim_int shaftsize, lshaftsize, mshaftsize, rknobsize, vknobsize, btnsize, lbtntype, mbtntype;
	slim_bool btndim, lbtnhit, mbtnhit, lshafthit, mshafthit;
	TRect r;

	SLIM_ENTER(TGenericWnd_ScrollDraw);

	TRect_SetRect(&r, &in_r[WAVE_SCROLLRECT_BAR]);
	if (in_horizontal) {
		r.fHeight = 1;
		shaftsize = in_r[WAVE_SCROLLRECT_SHAFT].fWidth;
		lshaftsize = in_r[WAVE_SCROLLRECT_LESSSHAFT].fWidth;
		mshaftsize = in_r[WAVE_SCROLLRECT_MORESHAFT].fWidth;
		rknobsize = in_r[WAVE_SCROLLRECT_REALKNOB].fWidth;
		vknobsize = in_r[WAVE_SCROLLRECT_VIRTUALKNOB].fWidth;
		lbtntype = WAVE_SCROLLBUTTON_LEFT;
		mbtntype = WAVE_SCROLLBUTTON_RIGHT;
		btnsize = in_r[WAVE_SCROLLRECT_LESSBUTTON].fWidth;
		SLIM_ASSERT(btnsize == in_r[WAVE_SCROLLRECT_MOREBUTTON].fWidth);
	} else {
		r.fWidth = 1;
		shaftsize = in_r[WAVE_SCROLLRECT_SHAFT].fHeight;
		lshaftsize = in_r[WAVE_SCROLLRECT_LESSSHAFT].fHeight;
		mshaftsize = in_r[WAVE_SCROLLRECT_MORESHAFT].fHeight;
		rknobsize = in_r[WAVE_SCROLLRECT_REALKNOB].fHeight;
		vknobsize = in_r[WAVE_SCROLLRECT_VIRTUALKNOB].fHeight;
		lbtntype = WAVE_SCROLLBUTTON_UP;
		mbtntype = WAVE_SCROLLBUTTON_DOWN;
		btnsize = in_r[WAVE_SCROLLRECT_LESSBUTTON].fHeight;
		SLIM_ASSERT(btnsize == in_r[WAVE_SCROLLRECT_MOREBUTTON].fHeight);
	}
	if (((in_hit & WAVE_SCROLLHIT_HORIZONTAL) != 0 && in_horizontal) ||
			((in_hit & WAVE_SCROLLHIT_VERTICAL) != 0 && !in_horizontal)) {
		lbtnhit = ((in_hit & WAVE_SCROLLHIT_LESSLINE) != 0) ? slim_true : slim_false;
		mbtnhit = ((in_hit & WAVE_SCROLLHIT_MORELINE) != 0) ? slim_true : slim_false;
		lshafthit = ((in_hit & WAVE_SCROLLHIT_LESSPAGE) != 0) ? slim_true : slim_false;
		mshafthit = ((in_hit & WAVE_SCROLLHIT_MOREPAGE) != 0) ? slim_true : slim_false;
	} else {
		lbtnhit = slim_false;
		mbtnhit = slim_false;
		lshafthit = slim_false;
		mshafthit = slim_false;
	}
	/* draw separator */
	TGraphics_SetColor(in_g, in_style->fScrollSeparatorColor);
	TGraphics_FillRect(in_g, &r);
	/* draw shaft & knob */
	if (vknobsize ==0 || (in_style->fScrollAutoHideKnob && shaftsize == rknobsize)) {
		TGraphics_SetColor(in_g, in_style->fScrollNoKnobShaftColor);
		TGraphics_FillRect(in_g, &in_r[WAVE_SCROLLRECT_SHAFT]);
		btndim = slim_true;
	} else {
		if (vknobsize == 0) {
			TGraphics_SetColor(in_g, in_style->fScrollShaftColor);
			TGraphics_FillRect(in_g, &in_r[WAVE_SCROLLRECT_SHAFT]);
		} else {
			TRect_SetRect(&r, &in_r[WAVE_SCROLLRECT_VIRTUALKNOB]);
			TGraphics_SetColor(in_g, in_style->fScrollKnobColor);
			TGraphics_Frame3DRect(in_g, &r, slim_true, in_style->fKnobBorder);
			TRect_Inset(&r, in_style->fKnobBorder, in_style->fKnobBorder);
			TGraphics_FillRect(in_g, &r);
			if (lshaftsize != 0) {
				TGraphics_SetColor(in_g, lshafthit ? in_style->fScrollHighlightShaftColor : in_style->fScrollShaftColor);
				TGraphics_FillRect(in_g, &in_r[WAVE_SCROLLRECT_LESSSHAFT]);
			}
			if (mshaftsize != 0) {
				TGraphics_SetColor(in_g, mshafthit ? in_style->fScrollHighlightShaftColor : in_style->fScrollShaftColor);
				TGraphics_FillRect(in_g, &in_r[WAVE_SCROLLRECT_MORESHAFT]);
			}
		}
		btndim = slim_false;
	}
	/* draw button */
	if (in_style->fScrollShowButton && btnsize > 0) {
		TGenericWnd_ScrollDrawButton(self, in_g, &in_r[WAVE_SCROLLRECT_LESSBUTTON], lbtntype, btndim, lbtnhit, in_style);
		TGenericWnd_ScrollDrawButton(self, in_g, &in_r[WAVE_SCROLLRECT_MOREBUTTON], mbtntype, btndim, mbtnhit, in_style);
	}
}

#if 0 /* The followings are the template of event handler function except for the above. */
static slim_bool
TGenericWnd_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleKeyPress);
	return slim_false;
}
static slim_bool
TGenericWnd_HandleKeyRelease(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleKeyRelease);
	return slim_false;
}
static slim_bool
TGenericWnd_HandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleMouseDown);
	return slim_false;
}
static slim_bool
TGenericWnd_HandleMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleMouseUp);
	return slim_false;
}
static slim_bool
TGenericWnd_HandleMouseMove(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleMouseMove);
	return slim_false;
}
static slim_bool
TGenericWnd_HandleMouseEnter(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleMouseEnter);
	return slim_false;
}
static slim_bool
TGenericWnd_HandleMouseExit(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleMouseExit);
	return slim_false;
}
static slim_bool
TGenericWnd_HandleAction(TWnd self, slim_int in_action, slim_int in_compotype, slim_opaque in_arg, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleAction);
	return slim_false;
}
static slim_bool
TGenericWnd_HandleGotFocus(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleGotFocus);
	return slim_false;
}
static slim_bool
TGenericWnd_HandleScrollLineUp(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleScrollLineUp);
	return slim_false;
}
static slim_bool
TGenericWnd_HandleScrollLineDown(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleScrollLineDown);
	return slim_false;
}
static slim_bool
TGenericWnd_HandleScrollPageUp(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleScrollPageUp);
	return slim_false;
}
static slim_bool
TGenericWnd_HandleScrollPageDown(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleScrollPageDown);
	return slim_false;
}
static slim_bool
TGenericWnd_HandleScrollAbsolute(TWnd self, slim_bool in_horizontal, slim_int in_pos, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleScrollAbsolute);
	return slim_false;
}
static slim_bool
TGenericWnd_HandleShow(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleShow);
	return slim_false;
}
static slim_bool
TGenericWnd_HandleHide(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleHide);
	return slim_false;
}
static slim_bool
TGenericWnd_HandleEnable(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleEnable);
	return slim_false;
}
static slim_bool
TGenericWnd_HandleDisable(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleDisable);
	return slim_false;
}
static slim_bool
TGenericWnd_HandleReshape(TWnd self, TRect *in_oldframe, TRect *in_newframe, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_HandleReshape);
	return slim_false;
}
#endif

/* window behavior function */

static slim_bool
TGenericWnd_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TGenericWnd_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TGenericWnd_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TGenericWnd_HandleFinalize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_CALCCONTENTRECT, in_event, TGenericWnd_HandleCalcContentRect);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_CALCSCROLLRECTS, in_event, TGenericWnd_HandleCalcScrollRects);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_ACTIVATE, in_event, TGenericWnd_HandleActivate);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_DEACTIVATE, in_event, TGenericWnd_HandleDeactivate);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEACTIVATE, in_event, TGenericWnd_HandleFrameActivate);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEDEACTIVATE, in_event, TGenericWnd_HandleFrameDeactivate);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TGenericWnd_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLPAINT, in_event, TGenericWnd_HandleScrollPaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEPAINT, in_event, TGenericWnd_HandleFramePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEDOWN, in_event, TGenericWnd_HandleFrameMouseDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEUP, in_event, TGenericWnd_HandleFrameMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEMOVE, in_event, TGenericWnd_HandleFrameMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEWHEEL, in_event, TGenericWnd_HandleMouseWheel);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_BEGINDIALOG, in_event, TGenericWnd_HandleBeginDialog);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_LOSTFOCUS, in_event, TGenericWnd_HandleLostFocus);
#if 0
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TGenericWnd_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYRELEASE, in_event, TGenericWnd_HandleKeyRelease);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, TGenericWnd_HandleMouseDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEUP, in_event, TGenericWnd_HandleMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEMOVE, in_event, TGenericWnd_HandleMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEENTER, in_event, TGenericWnd_HandleMouseEnter);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEEXIT, in_event, TGenericWnd_HandleMouseExit);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_ACTION, in_event, TGenericWnd_HandleAction);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_GOTFOCUS, in_event, TGenericWnd_HandleGotFocus);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLLINEUP, in_event, TGenericWnd_HandleScrollLineUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLLINEDOWN, in_event, TGenericWnd_HandleScrollLineDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLPAGEUP, in_event, TGenericWnd_HandleScrollPageUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLPAGEDOWN, in_event, TGenericWnd_HandleScrollPageDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLABSOLUTE, in_event, TGenericWnd_HandleScrollAbsolute);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SHOW, in_event, TGenericWnd_HandleShow);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_HIDE, in_event, TGenericWnd_HandleHide);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_ENABLE, in_event, TGenericWnd_HandleEnable);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_DISABLE, in_event, TGenericWnd_HandleDisable);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_RESHAPE, in_event, TGenericWnd_HandleReshape);
#endif
	default:
		return slim_false;
	}
}

/* API */

slim_bool
TWave_WndClass_Initialize(TWave *in_wave)
{
	slim_int i;
	TWndClassHandle classHandle;

	SLIM_ENTER(TWave_WndClass_Initialize);

	for (i = 0; i < WAVE_CONFIG_MAX_WNDCLASS; i++) {
		in_wave->fWndClasses[i].fOverridedClass = -1;
		in_wave->fWndClasses[i].fClassName = slim_nil;
		in_wave->fWndClasses[i].fWindowClass = slim_nil;
	}
	classHandle = TWave_WndClass_Register(in_wave, &in_wave->fGenericWndClass, -1, SLIM_ROUNDUP_P2(0, SLIM_CONFIG_CC_STRUCTALIGN), TGenericWnd_WndBehaviorProc);
	TWave_WndClass_SetClassName(in_wave, classHandle, SLIM_T("Generic"));
	in_wave->fGenericWndClass.fMyClass = -1;
	in_wave->fGenericWndClass.fBaseClass = -1;
	SLIM_ASSERT(SLIM_POWEROF2(SLIM_CONFIG_CC_STRUCTALIGN)); /* check to use SLIM_ROUNDUP_P2 in the next line. */
	return slim_true;
}

void
TWave_WndClass_Finalize(TWave *in_wave)
{
 	TWndClassHeader *p;
	slim_int i;

	SLIM_ENTER(TWave_WndClass_Finalize);

	for (i = 0; i < WAVE_CONFIG_MAX_WNDCLASS; i++) {
		p = &in_wave->fWndClasses[i];
		if (p->fWindowClass && p->fClassName)
			TFixedString_Delete(p->fClassName);
		p->fOverridedClass = -1;
		p->fClassName = slim_nil;
		p->fWindowClass = slim_nil;
	}
}

static slim_int
TWave_WndClass_AppendClass(TWave *in_wave, TWndClassHeader *in_header)
{
	TWndClassHeader *p;
	slim_int i;

	for (i = 0; i < WAVE_CONFIG_MAX_WNDCLASS; i++) {
		p = &in_wave->fWndClasses[i];
		if (p->fWindowClass == slim_nil)
			break;	/* find empty class storage */
	}
	if (i == WAVE_CONFIG_MAX_WNDCLASS)
		return -1;	/* not found */
	slim_memcpy(p, in_header, sizeof(TWndClassHeader));
	return i;
}

TWndClassHandle
TWave_WndClass_Register(TWave *in_wave, TWndClass *out_class, TWndClassHandle in_base, slim_int in_auxsize, WndBehaviorProc in_proc)
{
	TWndClassHeader head;
	TWndClassHandle hdl;
	TWndClass *pBase;

	SLIM_ENTER(TWave_WndClass_Register);

	hdl = TWave_WndClass_LookupByClassPointer(in_wave, out_class);
	if (hdl >= 0) {
		/* already registered */
		return hdl;
	}
	if (in_base < 0) {
		pBase = &in_wave->fGenericWndClass;
	} else {
		pBase = TWave_WndClass_ClassPointer(in_wave, in_base);
	}
	out_class->fBaseClass = TWave_WndClass_LookupByClassPointer(in_wave, pBase);
	if (in_proc == slim_nil) {
		in_proc = TGenericWnd_WndBehaviorProc;
	}
	out_class->fBehaviorProc = in_proc;
	SLIM_ASSERT(SLIM_POWEROF2(SLIM_CONFIG_CC_STRUCTALIGN)); /* check to use SLIM_ROUNDUP_P2 in the next line. */
	if (out_class == &in_wave->fGenericWndClass)
		out_class->fAuxDataSize = 0;
	else
		out_class->fAuxDataSize = pBase->fAuxDataSize + SLIM_ROUNDUP_P2(in_auxsize, SLIM_CONFIG_CC_STRUCTALIGN);
	out_class->fClassStyle = slim_nil;
	out_class->fClassMode = slim_nil;

	slim_memset(&head, 0, sizeof(head));
	head.fOverridedClass = -1;
	head.fClassName = slim_nil;
	head.fWindowClass = out_class;

	hdl = TWave_WndClass_AppendClass(in_wave, &head);
	out_class->fMyClass = hdl;
	return hdl;
}

TWndClassHandle
TWave_WndClass_RegisterOverride(TWave *in_wave, TWndClass *out_class, TWndClassHandle in_base, WndBehaviorProc in_proc)
{
	TWndClassHeader header;
	TWndClassHandle ret;
	slim_int idx = in_base;
	TFixedString tmp;

	SLIM_ENTER(TWave_WndClass_RegisterOverride);

	slim_memcpy(&header, &in_wave->fWndClasses[idx], sizeof(header));
	out_class->fBaseClass = header.fWindowClass->fBaseClass;
	out_class->fBehaviorProc = in_proc;
	SLIM_ASSERT(SLIM_POWEROF2(SLIM_CONFIG_CC_STRUCTALIGN)); /* check to use SLIM_ROUNDUP_P2 in the next line. */
	out_class->fAuxDataSize = header.fWindowClass->fAuxDataSize;
	out_class->fClassStyle = slim_nil;
	out_class->fClassMode = slim_nil;

	tmp = header.fClassName;
	header.fClassName = slim_nil;
	ret = TWave_WndClass_AppendClass(in_wave, &header);
	header.fWindowClass->fMyClass = ret;
	if (header.fOverridedClass >= 0) {
		TWndClassHeader header1, header2;
		slim_int idx, last;

		header1 = header;
		last = ret;
		ret = header.fOverridedClass;
		while (header1.fOverridedClass >= 0) {
			idx = header1.fOverridedClass;
			slim_memcpy(&header2, &in_wave->fWndClasses[idx], sizeof(TWndClassHeader));
			if (header2.fOverridedClass == -1)
				header1.fOverridedClass = last;
			else
				header1.fOverridedClass = header2.fOverridedClass;
			slim_memcpy(&in_wave->fWndClasses[idx], &header1, sizeof(TWndClassHeader));
			slim_memcpy(&in_wave->fWndClasses[last], &header2, sizeof(TWndClassHeader));
			header1.fWindowClass->fMyClass = idx;
			header2.fWindowClass->fMyClass = last;
			header1 = header2;
		}
	}
	header.fOverridedClass = ret;
	header.fClassName = tmp;
	header.fWindowClass = out_class;
	slim_memcpy(&in_wave->fWndClasses[idx], &header, sizeof(TWndClassHeader));
	header.fWindowClass->fMyClass = idx;

	return in_base;
}

slim_bool
TWave_WndClass_UnregisterClass(TWave *in_wave, TWndClass *in_class)
{
	TWndClassHeader *header;
	slim_int i, hdl;

	SLIM_ENTER(TWave_WndClass_UnregisterClass);

	hdl = (slim_int)in_class->fMyClass;
	if (hdl < 0)
		return slim_false;
	if (in_wave->fWndClasses[hdl].fOverridedClass >= 0) {
		/* This is overriding class. */
		return TWave_WndClass_UnregisterOverride(in_wave, in_class);
	}

	/* check other classes depending on me */
	header = &in_wave->fWndClasses[0];
	for (i = 0; i < WAVE_CONFIG_MAX_WNDCLASS; i++, header++) {
		if (header->fWindowClass) {
			if (header->fOverridedClass == hdl) {
				/* someone is overriding me */
				return slim_false;
			}
			if (header->fWindowClass->fBaseClass == hdl) {
				/* someone is based me */
				return slim_false;
			}
		}
	}

	/* ready to unregister */
	header = &in_wave->fWndClasses[hdl];
	if (header->fClassName)
		TFixedString_Delete(header->fClassName);
	header->fWindowClass = slim_nil;

	return slim_true;
}

slim_bool
TWave_WndClass_UnregisterOverride(TWave *in_wave, TWndClass *in_class)
{
	TWndClassHeader *header;
	slim_int hdl, overrided;

	SLIM_ENTER(TWave_WndClass_UnregisterOverride);

	hdl = (slim_int)in_class->fMyClass;
	if (hdl < 0)
		return slim_false;
	header = &in_wave->fWndClasses[hdl];
	if (header->fClassName)
		TFixedString_Delete(header->fClassName);

	overrided = (slim_int)header->fOverridedClass;
	if (overrided >= 0) {
		slim_memcpy(header, &in_wave->fWndClasses[overrided], sizeof(*header));
		header->fWindowClass->fMyClass = hdl;
		in_wave->fWndClasses[overrided].fWindowClass = slim_nil;
	}
	
	return slim_true;
}

void
TWave_WndClass_SetClassName(TWave *in_wave, TWndClassHandle in_class, slim_char *in_class_name)
{
	TWndClassHeader *header;
	slim_int idx = in_class;

	SLIM_ENTER(TWave_WndClass_SetClassName);

	header = &in_wave->fWndClasses[idx];
	if (header->fClassName)
		TFixedString_Delete(header->fClassName);
	header->fClassName = FixedString_NewCS(in_class_name);
}

TWndClassHandle
TWave_WndClass_LookupByName(TWave *in_wave, slim_char *in_class_name)
{
	TWndClassHeader *p;
	slim_int ret, i, namelen;

	SLIM_ENTER(TWave_WndClass_LookupByName);

	ret = -1;
	namelen = slim_strlen (in_class_name);
	if (namelen == 0)
		return -1;
	for (i = 0; i < WAVE_CONFIG_MAX_WNDCLASS; i++){
		p = &in_wave->fWndClasses[i];
		if (p->fWindowClass && p->fClassName) {
			if (TFixedString_EqualSS(p->fClassName, in_class_name, namelen)) {
				ret = i;
				break;
			}
		}
	}
	return ret;
}

TWndClassHandle
TWave_WndClass_LookupByClassPointer(TWave *in_wave, TWndClass *in_class)
{
	TWndClassHeader *p;
	slim_int ret, i;

	SLIM_ENTER(TWave_WndClass_LookupByClassPoitner);

	ret = -1;
	for (i = WAVE_CONFIG_MAX_WNDCLASS - 1; i >= 0; i--) {
		p = &in_wave->fWndClasses[i];
		if (p->fWindowClass == in_class) {
			ret = i;
			for (i--; i >= 0; i--) {
				p = &in_wave->fWndClasses[i];
				if (p->fWindowClass && p->fOverridedClass == ret) {
					ret = i;
				}
			}
			break;
		}
	}
	return ret;
}

TWndClass *
TWave_WndClass_OverridedClass(TWave *in_wave, TWndClass *in_class)
{
	slim_int hdl;

	SLIM_ENTER(TWave_WndClass_OverridedClass);

	if (in_class->fMyClass < 0)
		return slim_nil;
	hdl = in_wave->fWndClasses[in_class->fMyClass].fOverridedClass;
	if (hdl < 0)
		hdl = in_class->fBaseClass;
	return in_wave->fWndClasses[hdl].fWindowClass;
}

slim_bool
TWave_WndClass_SendClassEvent(TWave *in_wave, TWndClassHandle in_class_handle, TEvent *in_event)
{
	WndBehaviorProc proc;
	TWndClass *pClass;

	pClass = TWave_WndClass_ClassPointer(in_wave, in_class_handle);
	proc = pClass->fBehaviorProc;
	if (proc == slim_nil)
		return slim_false;
	return (*proc)(slim_nil, in_event);
}

slim_bool
TWave_WndClass_DumpDebugInfo(TWaveContext _in_wave, slim_int in_context, slim_bool (*dump)(slim_int in_context, slim_opaque in_self, slim_opaque in_parent, slim_int in_size, slim_byte *in_data))
{
	TWndClassHeader *p;
	slim_int i;
	TWave *in_wave = (TWave *)_in_wave;

	for (i = 0; i < WAVE_CONFIG_MAX_WNDCLASS; i++){
		p = &in_wave->fWndClasses[i];
		if (!p->fWindowClass)
			continue;
		if (p->fClassName) {
			dump(in_context, (slim_opaque)0, (slim_opaque)i, TFixedString_Length(p->fClassName), TFixedString_Lock(p->fClassName));
			TFixedString_Unlock(p->fClassName);
		} else {
			slim_char *tmp = SLIM_T("*");
			dump(in_context, (slim_opaque)0, (slim_opaque)i, 1, (unsigned char *)tmp);
		}
	}
	dump(in_context, 0, 0, 0, 0);
	return slim_false;
}
