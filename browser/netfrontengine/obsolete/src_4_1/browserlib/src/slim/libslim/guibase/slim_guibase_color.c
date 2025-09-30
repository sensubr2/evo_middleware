/*
	slim_guibase_color.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

SLIM_API TColor
Color_FromHSV(slim_int in_h, slim_int in_s, slim_int in_v)
{
	slim_int r, g, b;
	slim_int f, p, q, t, i, h;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	r = 0;
	g = 0;
	b = 0;
#endif
	SLIM_INT_UNINITIALIZE(r);
	SLIM_INT_UNINITIALIZE(g);
	SLIM_INT_UNINITIALIZE(b);

	h = in_h / 60;
	f = h % 256;
	i = (h - f) / 256;
	p = in_v * (256 - in_s);
	q = in_v * (256 - (in_s * f / 256));
	t = in_v * (256 - (in_s * (256 - f) / 256));
	p /= 256;
	q /= 256;
	t /= 256;
	switch (i){
	case 0: r = in_v; g = t; b = p; break;
	case 1: r = q; g = in_v; b = p; break;
	case 2: r = p; g = in_v; b = t; break;
	case 3: r = p; g = q; b = in_v; break;
	case 4: r = t; g = p; b = in_v; break;
	case 5: r = in_v; g = p; b = q; break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	r = SLIM_MIN(255, r);
	g = SLIM_MIN(255, g);
	b = SLIM_MIN(255, b);
	return SLIM_COLOR_RGB(r, g, b);
}

SLIM_API void
TColor_ToHSV(TColor self, slim_int *out_h, slim_int *out_s, slim_int *out_v)
{
	slim_int r, g, b;
	slim_int pmax, pmin;
	slim_int h, s, v;
	slim_int d;

	r = SLIM_COLOR_PEEK_RED(self);
	g = SLIM_COLOR_PEEK_GREEN(self);
	b = SLIM_COLOR_PEEK_BLUE(self);

	pmax = SLIM_MAX(r, SLIM_MAX(g, b));
	pmin = SLIM_MIN(r, SLIM_MIN(g, b));
	v = pmax;
	s = (pmax != 0) ? ((pmax - pmin) * 256 / pmax) : 0;
	s = SLIM_MIN(255, s);
	if (s == 0) {
		h = 0;
	} else {
		d = pmax - pmin;
		if (r == pmax) {
			h = (g - b) * 60 * 256 / d;
		} else if (g == pmax) {
			h = 120 * 256 + (b - r) * 60 * 256 / d;
		} else if (b == pmax) {
			h = 240 * 256 + (r - g) * 60 * 256 / d;
		} else {
			h = 0;
			SLIM_ASSERT(slim_false);
		}
		if (h < 0) {
			h += 360 * 256;
		}
	}
	*out_h = h;
	*out_s = s;
	*out_v = v;
}
