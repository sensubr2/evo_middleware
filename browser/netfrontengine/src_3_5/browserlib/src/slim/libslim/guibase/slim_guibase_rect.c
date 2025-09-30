/*
	slim_guibase_rect.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/* macro */

#define TRect_CheckWH(self) slim_true

/* function */

#ifndef TRect_CheckWH
static slim_bool
TRect_CheckWH(TRect *self)
{
	SLIM_ENTER(TRect_CheckWH);

	if (self->fWidth < 0 || self->fHeight < 0) {
		if (self->fWidth < 0) {
			self->fWidth = 0;
		}
		if (self->fHeight < 0) {
			self->fHeight = 0;
		}
		SLIM_ASSERT_INFO(slim_false);
		return slim_false;
	}
	return slim_true;
}
#endif

/* API */

SLIM_API slim_bool
TRect_SetXYWH(TRect *self, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height)
{
	SLIM_ENTER(TRect_SetXYWH);

	self->fX = in_x;
	self->fY = in_y;
	self->fWidth = in_width;
	self->fHeight = in_height;
	return TRect_CheckWH(self);
}

SLIM_API slim_bool
TRect_SetXYXY(TRect *self, slim_int in_x1, slim_int in_y1, slim_int in_x2, slim_int in_y2)
{
	SLIM_ENTER(TRect_SetXYXY);

	self->fX = in_x1;
	self->fY = in_y1;
	self->fWidth = in_x2 - in_x1;
	self->fHeight = in_y2 - in_y1;
	return TRect_CheckWH(self);
}

SLIM_API void
TRect_SetRect(TRect *self, TRect *in_r)
{
	SLIM_ENTER(TRect_SetRect);

	*self = *in_r;
}

SLIM_API void
TRect_Swap(TRect *self, TRect *inout_r)
{
	TRect wr;

	SLIM_ENTER(TRect_Swap);

	wr = *self;
	*self = *inout_r;
	*inout_r = wr;
}

SLIM_API slim_bool
TRect_IsEmpty(TRect *self)
{
	SLIM_ENTER(TRect_IsEmpty);

	return ((self->fWidth == 0 || self->fHeight == 0) ? slim_true : slim_false);
}

SLIM_API slim_bool
TRect_IsEqual(TRect *self, TRect *in_r)
{
	SLIM_ENTER(TRect_IsEqual);

	return ((self->fX == in_r->fX && self->fY == in_r->fY &&
			self->fWidth == in_r->fWidth && self->fHeight == in_r->fHeight) ? slim_true : slim_false);
}

SLIM_API slim_bool
TRect_IsPointIn(TRect *self, slim_int in_x, slim_int in_y)
{
	SLIM_ENTER(TRect_IsPointIn);

	return ((self->fX <= in_x && in_x < self->fX + self->fWidth &&
			self->fY <= in_y && in_y < self->fY + self->fHeight) ? slim_true : slim_false);
}

SLIM_API slim_bool
TRect_IsRectIn(TRect *self, TRect *in_r)
{
	SLIM_ENTER(TRect_IsRectIn);

	return ((self->fX <= in_r->fX && in_r->fX + in_r->fWidth <= self->fX + self->fWidth &&
			self->fY <= in_r->fY && in_r->fY + in_r->fHeight <= self->fY + self->fHeight) ? slim_true : slim_false);
}

SLIM_API slim_bool
TRect_IntersectRect(TRect *self, TRect *in_r, TRect *out_r)
{
	slim_int r0r, r0b, r1r, r1b;

	SLIM_ENTER(TRect_IntersectRect);

	r0r = self->fX + self->fWidth;
	r0b = self->fY + self->fHeight;
	r1r = in_r->fX + in_r->fWidth;
	r1b = in_r->fY + in_r->fHeight;
	if (r0r <= in_r->fX || r1r <= self->fX || r0b <= in_r->fY || r1b <= self->fY) {
		if (out_r != slim_nil) {
			TRect_SetXYWH(out_r, 0, 0, 0, 0);
		}
		return slim_false;
	}
	if (out_r == slim_nil) {
		return slim_true;
	}
	if (self->fX > in_r->fX) {
		out_r->fX = self->fX;
	} else {
		out_r->fX = in_r->fX;
	}
	if (r0r < r1r) {
		out_r->fWidth = r0r - out_r->fX;
	} else {
		out_r->fWidth = r1r - out_r->fX;
	}
	if (self->fY > in_r->fY) {
		out_r->fY = self->fY;
	} else {
		out_r->fY = in_r->fY;
	}
	if (r0b < r1b) {
		out_r->fHeight = r0b - out_r->fY;
	} else {
		out_r->fHeight = r1b - out_r->fY;
	}
	return slim_true;
}

SLIM_API slim_bool
TRect_UnionRect(TRect *self, TRect *in_r, TRect *out_r)
{
	slim_int r0r, r0b, r1r, r1b;

	SLIM_ENTER(TRect_UnionRect);

	if (TRect_IsEmpty(self) && TRect_IsEmpty(in_r)) {
		if (out_r != slim_nil) {
			TRect_SetXYWH(out_r, 0, 0, 0, 0);
		}
		return slim_false;
	}
	if (out_r == slim_nil) {
		return slim_true;
	}
	if (TRect_IsEmpty(self)) {
		TRect_SetRect(out_r, in_r);
	} else if (TRect_IsEmpty(in_r)) {
		TRect_SetRect(out_r, self);
	} else {
		r0r = self->fX + self->fWidth;
		r0b = self->fY + self->fHeight;
		r1r = in_r->fX + in_r->fWidth;
		r1b = in_r->fY + in_r->fHeight;
		out_r->fX = SLIM_MIN(self->fX, in_r->fX);
		out_r->fWidth = SLIM_MAX(r0r, r1r) - out_r->fX;
		out_r->fY = SLIM_MIN(self->fY, in_r->fY);
		out_r->fHeight = SLIM_MAX(r0b, r1b) - out_r->fY;
	}
	return slim_true;
}

void
TRect_UnionRect2(TRect *self, TRect *in_r, TRect *out_r)
{
	slim_int r0r, r0b, r1r, r1b;

	SLIM_ENTER(TRect_UnionRect2);

	r0r = self->fX + self->fWidth;
	r0b = self->fY + self->fHeight;
	r1r = in_r->fX + in_r->fWidth;
	r1b = in_r->fY + in_r->fHeight;
	out_r->fX = SLIM_MIN(self->fX, in_r->fX);
	out_r->fWidth = SLIM_MAX(r0r, r1r) - out_r->fX;
	out_r->fY = SLIM_MIN(self->fY, in_r->fY);
	out_r->fHeight = SLIM_MAX(r0b, r1b) - out_r->fY;
}

/* out_r should point to TRect[4] or more */
SLIM_API slim_int
TRect_SubRect(TRect *self, TRect *in_r, TRect *out_r)
{
	TRect r1;
	slim_int r0r, r0b, r1r, r1b;
	slim_int w, h, n;

	SLIM_ENTER(TRect_SubRect);

	if (TRect_IntersectRect(self, in_r, &r1)) {
		r0r = self->fX + self->fWidth;
		r0b = self->fY + self->fHeight;
		r1r = r1.fX + r1.fWidth;
		r1b = r1.fY + r1.fHeight;
		n = 0;
		w = r1r - self->fX;
		h = r1.fY - self->fY;
		if (w > 0 && h > 0) {
			TRect_SetXYWH(&out_r[n++], self->fX, self->fY, w, h);
		}
		w = r0r - r1r;
		h = r1b - self->fY;
		if (w > 0 && h > 0) {
			TRect_SetXYWH(&out_r[n++], r1r, self->fY, w, h);
		}
		w = r1.fX - self->fX;
		h = r0b - r1.fY;
		if (w > 0 && h > 0) {
			TRect_SetXYWH(&out_r[n++], self->fX, r1.fY, w, h);
		}
		w = r0r - r1.fX;
		h = r0b - r1b;
		if (w > 0 && h > 0) {
			TRect_SetXYWH(&out_r[n++], r1.fX, r1b, w, h);
		}
		return n;
	} else {
		TRect_SetRect(&out_r[0], self);
		return 1;
	}
}

SLIM_API void
TRect_Offset(TRect *self, slim_int in_dx, slim_int in_dy)
{
	SLIM_ENTER(TRect_Offset);

	self->fX += in_dx;
	self->fY += in_dy;
}

SLIM_API void
TRect_Offset0(TRect *self)
{
	SLIM_ENTER(TRect_Offset0);

	self->fX = 0;
	self->fY = 0;
}

SLIM_API slim_bool
TRect_Inflate(TRect *self, slim_int in_dx, slim_int in_dy)
{
	SLIM_ENTER(TRect_Inflate);

	self->fWidth += in_dx;
	self->fHeight += in_dy;
	return TRect_CheckWH(self);
}

SLIM_API slim_bool
TRect_Inset(TRect *self, slim_int in_dx, slim_int in_dy)
{
	SLIM_ENTER(TRect_Inset);

	self->fX += in_dx;
	self->fY += in_dy;
	self->fWidth -= in_dx * 2;
	self->fHeight -= in_dy * 2;
	return TRect_CheckWH(self);
}

SLIM_API slim_bool
TRect_InsetEdges(TRect *self, slim_int in_dtop, slim_int in_dright, slim_int in_dbottom, slim_int in_dleft)
{
	self->fX += in_dleft; self->fY += in_dtop;
	self->fWidth -= in_dleft + in_dright;
	self->fHeight -= in_dtop + in_dbottom;
	return slim_true;	/* Ugh!: ?? return TRect_CheckWH(self); ?? */
}

SLIM_API slim_bool
TRect_Resize(TRect *self, slim_int in_width, slim_int in_height, slim_int in_twidth, slim_int in_theight)
{
	slim_int x1, y1, x2, y2;

	SLIM_ENTER(TRect_Resize);

	x1 = self->fX, x2 = x1 + self->fWidth;
	y1 = self->fY, y2 = y1 + self->fHeight;
	if (in_width != in_twidth) {
		x1 = x1 * in_twidth / in_width + (x1 * in_twidth % in_width == 0 ? 0 : 1);
		x2 = x2 * in_twidth / in_width + (x2 * in_twidth % in_width == 0 ? 0 : 1);
	}
	if (in_height != in_theight) {
		y1 = y1 * in_theight / in_height + (y1 * in_theight % in_height == 0 ? 0 : 1);
		y2 = y2 * in_theight / in_height + (y2 * in_theight % in_height == 0 ? 0 : 1);
	}
	return TRect_SetXYXY(self, x1, y1, x2, y2);
}

/*
void
waveResizePoint(slim_int in_x, slim_int in_y, slim_int *out_x, slim_int *out_y,
		slim_int in_width, slim_int in_height, slim_int in_twidth, slim_int in_theight)
{
	SLIM_ENTER(waveResizePoint);

	if (in_width != in_twidth) {
		in_x = in_x * in_twidth / in_width + (in_x * in_twidth % in_width == 0 ? 0 : 1);
	}
	if (in_height != in_theight) {
		in_y = in_y * in_theight / in_height + (in_y * in_theight % in_height == 0 ? 0 : 1);
	}
	*out_x = in_x;
	*out_y = in_y;
}
*/
