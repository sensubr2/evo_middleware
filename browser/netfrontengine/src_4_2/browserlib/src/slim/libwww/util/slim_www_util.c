/*
	slim_www_util.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/htcl.h>
#include <slim/private/token/hten.h>
#include <slim/private/token/cssmt.h>
#include <slim/private/token/imt.h>

extern slim_bool TCSSParser_ParseMediaQueryList(TCSSParser *iself, slim_int in_end_c, slim_int *out_media_types);

/* API */

/* TFrameSetInfo */

void
TFrameSetInfo_Tidy(TFrameSetInfo *self, slim_bool in_new)
{
	if (!in_new) {
		if (self->fRowsStr)
			TFixedString_Delete(self->fRowsStr);
		if (self->fColsStr)
			TFixedString_Delete(self->fColsStr);
		if (self->fFrameInfoHandle)
			slim_handle_free(self->fFrameInfoHandle);
	}
	self->fRowsStr = slim_nil;
	self->fColsStr = slim_nil;
	self->fRows = 0;
	self->fCols = 0;
	self->fBorderWidth = 0;
	self->fFrameInfoHandle = slim_nil;
}

void
TFrameSetInfo_Move(TFrameSetInfo *in_dest, TFrameSetInfo *in_src)
{
	TFrameSetInfo_Tidy(in_dest, slim_false);
	slim_memcpy(in_dest, in_src, sizeof(TFrameSetInfo));
	TFrameSetInfo_Tidy(in_src, slim_true);
}

slim_bool
TFrameSetInfo_Duplicate(TFrameSetInfo *in_dest, TFrameSetInfo *in_src)
{
	void *p, *q;

	/* for safety */
	SLIM_ASSERT(in_src->fRowsStr && in_src->fColsStr);
	if (!in_src->fRowsStr || !in_src->fColsStr)
		return slim_false;

	TFrameSetInfo_Tidy(in_dest, slim_false);
	in_dest->fRowsStr = FixedString_NewFS(in_src->fRowsStr);
	in_dest->fColsStr = FixedString_NewFS(in_src->fColsStr);
	if (in_src->fFrameInfoHandle != slim_nil) {
		SLIM_FROM_PUSH(SLIM_LAYOUT_FROM_EDITOR);
		in_dest->fFrameInfoHandle = slim_handle_alloc((in_src->fCols + in_src->fRows) * sizeof(TFrameInfo));
		SLIM_FROM_POP();
		if (in_dest->fFrameInfoHandle == slim_nil){
			TFrameSetInfo_Tidy(in_dest, slim_false);
			return slim_false;
		}
		p = slim_handle_locate(in_src->fFrameInfoHandle);
		q = slim_handle_locate(in_dest->fFrameInfoHandle);
		slim_memcpy(q, p, (in_src->fCols + in_src->fRows) * sizeof(TFrameInfo));
		slim_handle_unlocate(in_dest->fFrameInfoHandle);
		slim_handle_unlocate(in_src->fFrameInfoHandle);
	}
	in_dest->fRows = in_src->fRows;
	in_dest->fCols = in_src->fCols;
	in_dest->fBorderWidth = in_src->fBorderWidth;
	return slim_true;
}

TFrameSetSchema *
TFrameSetInfo_MakeFrameSetSchema(TFrameSetInfo *self)
{
	TFrameInfo *frameinfo;
	slim_char *rows_s, *cols_s;
	slim_int rows_len, cols_len, rows, cols, *size_array, i, *size_unit_array;
	TFrameSetSchema *schema;

	schema = slim_nil; size_array = slim_nil; size_unit_array = slim_nil;

	rows = self->fRows;
	cols = self->fCols;
	schema = slim_memory_alloc(FrameSetSchema_StructSize(rows, cols));
	if (schema == slim_nil)
		goto error_exit;
	size_array = slim_memory_alloc(sizeof(slim_int) * SLIM_MAX(rows, cols));
	if (size_array == slim_nil)
		goto error_exit;
	size_unit_array = slim_memory_alloc(sizeof(slim_int) * SLIM_MAX(rows, cols));
	if (size_unit_array == slim_nil)
		goto error_exit;

	rows_s = TFixedString_Locate(self->fRowsStr);
	cols_s = TFixedString_Locate(self->fColsStr);
	rows_len = TFixedString_Length(self->fRowsStr);
	cols_len = TFixedString_Length(self->fColsStr);
	frameinfo = slim_handle_locate(self->fFrameInfoHandle);

	schema->fRows = rows; schema->fCols = cols;
	schema->fUsePixelSize = slim_false;
	schema->fBorderSize = self->fBorderWidth;

	slim_www_parse_html_rows_cols(cols_s, cols_len, size_array, size_unit_array);
	for (i = 0; i < cols; i++){
		schema->fFrameSchema[i].fAbstractSize = size_array[i];
		switch (size_unit_array[i]){
		case SLIM_C('%'):	schema->fFrameSchema[i].fAbstractSizeUnit = SLIM_FRAMESCHEMA_PERCENT; break;
		case SLIM_C('*'):	schema->fFrameSchema[i].fAbstractSizeUnit = SLIM_FRAMESCHEMA_STAR; break;
		default:			schema->fFrameSchema[i].fAbstractSizeUnit = SLIM_FRAMESCHEMA_PIXEL; break;
		}
		schema->fFrameSchema[i].fBorderColor = frameinfo[i].fBorderColor;
		schema->fFrameSchema[i].fFrameBorderStyle = frameinfo[i].fFrameBorderStyle;
		schema->fFrameSchema[i].fNoResize = frameinfo[i].fNoResize;
	}
	slim_www_parse_html_rows_cols(rows_s, rows_len, size_array, size_unit_array);
	for (i = 0; i < rows; i++){
		schema->fFrameSchema[cols + i].fAbstractSize = size_array[i];
		switch (size_unit_array[i]){
		case SLIM_C('%'):	schema->fFrameSchema[cols + i].fAbstractSizeUnit = SLIM_FRAMESCHEMA_PERCENT; break;
		case SLIM_C('*'):	schema->fFrameSchema[cols + i].fAbstractSizeUnit = SLIM_FRAMESCHEMA_STAR; break;
		default:			schema->fFrameSchema[cols + i].fAbstractSizeUnit = SLIM_FRAMESCHEMA_PIXEL; break;
		}
		schema->fFrameSchema[cols + i].fBorderColor = frameinfo[cols + i].fBorderColor;
		schema->fFrameSchema[cols + i].fFrameBorderStyle = frameinfo[cols + i].fFrameBorderStyle;
		schema->fFrameSchema[cols + i].fNoResize = frameinfo[cols + i].fNoResize;
	}

	slim_handle_unlocate(self->fFrameInfoHandle);
	TFixedString_Unlocate(self->fRowsStr);
	TFixedString_Unlocate(self->fColsStr);
	slim_memory_free(size_array);
	slim_memory_free(size_unit_array);
	return schema;

error_exit:
	if (schema)
		slim_memory_free(schema);
	if (size_array)
		slim_memory_free(size_array);
	if (size_unit_array)
		slim_memory_free(size_unit_array);
	return slim_nil;
}

/* www value */
slim_int
slim_www_ss_atoi(slim_char *in_s, slim_int in_len, slim_char **out_s, slim_int *out_len)
{
	slim_int retval;
	retval = slim_ss_atoi(in_s, in_len, out_s, out_len);
	if (retval > SLIM_CONFIG_WWW_VALUE_MAX)
		return SLIM_CONFIG_WWW_VALUE_MAX;
	if (retval < SLIM_CONFIG_WWW_VALUE_MIN)
		return SLIM_CONFIG_WWW_VALUE_MIN;
	return retval;
}

slim_int
slim_www_ss_atoui(slim_char *in_s, slim_int in_len, slim_char **out_s, slim_int *out_len)
{
	slim_word retval;
	retval = slim_ss_atoui(in_s, in_len, out_s, out_len);
	if (retval > SLIM_CONFIG_WWW_VALUE_MAX)
		return SLIM_CONFIG_WWW_VALUE_MAX;
	SLIM_ASSERT((slim_int)retval >= 0);
	return retval;
}

slim_bool
slim_www_read_width_height(slim_char *in_s, slim_int in_len, slim_bool in_ignore_asterisk,
						   slim_int *out_n, slim_bool *out_percent)
{
	slim_char *t;
	slim_int tlen;
	slim_int n, frac = 0, frac_count = 0;

	n = slim_www_ss_atoui(in_s, in_len, &t, &tlen);
	if (tlen > 0 && *t == SLIM_C('.')) {
		t++; tlen--;
		while (tlen > 0) {
			if (!slim_isdigit(*t))
				break;
			frac_count++;
			if (frac_count <= SLIM_DECIMAL_FIXED_POINT_FIGURE)
				frac = frac * 10 + (*t - SLIM_C('0'));
			t++; tlen--;
		}
		for (; frac_count < SLIM_DECIMAL_FIXED_POINT_FIGURE; frac_count++)
			frac *= 10;
	} else if (in_s == t) {
		return slim_false;
	}
	if (tlen > 0 && *t == SLIM_C('%')) {
		*out_n = n * SLIM_DECIMAL_FIXED_POINT_DENOM(1) + frac;
		*out_percent = slim_true;
	} else if (in_ignore_asterisk && tlen > 0 && *t == SLIM_C('*')) {
		return slim_false;
	} else {
		*out_n = n;
		*out_percent = slim_false;
	}
	return slim_true;
}

/* coordinate conversion util */
slim_int
slim_www_adjust_coord(slim_int in_a, slim_int in_b, slim_int in_x)
{
	/**********************************************************
		calc in_a * in_b / in_x	(with considering overflow)
		assume in_a, in_b >=0 and in_x > 0
			(otherwise slim_www_adjust_coord2 is available)
	**********************************************************/

	SLIM_ASSERT(in_x > 0 && in_a >= 0 && in_b >= 0);

	if (in_b == in_x)
		return in_a;
	if (in_a == in_x)
		return in_b;
	if (in_a == 0 || in_b == 0)
		return 0;

	if ((in_a <= SLIM_SHORT_MAX && in_b <= SLIM_SHORT_MAX) || in_a <= 0x3FFFFFFF / in_b) {
		/*****************************************************
			in_a * in_b * 2 < SLIM_INT_MAX, never overflow
		*****************************************************/
		return ((in_a * in_b * 2 / in_x) + 1) / 2;
	}else {
		slim_word ah, al, bh, bl, xh, xl;	/* 16bit segments of in_a, in_b, in_x */
		slim_word p1, p2, p3, p4;			/* 16bit segments of product in_a * in_b */
		slim_word qh, ql, q, r;				/* quotient in_a * in_b / in_c and its remainder */
		slim_word t1, t2, t3, tt, qt;

		ah = ((slim_word)in_a & 0xFFFF0000) >> 16;	/* 0 <= ah <= 0x7FFF */
		al = ((slim_word)in_a & 0x0000FFFF);		/* 0 <= al <= 0xFFFF */
		bh = ((slim_word)in_b & 0xFFFF0000) >> 16;	/* 0 <= bh <= 0x7FFF */
		bl = ((slim_word)in_b & 0x0000FFFF);		/* 0 <= bl <= 0xFFFF */
		xh = ((slim_word)in_x & 0xFFFF0000) >> 16;	/* 0 <= xh <= 0x7FFF */
		xl = ((slim_word)in_x & 0x0000FFFF);		/* 0 <= xl <= 0xFFFF */

		t1 = ah * bh;								/* 0 <= t1 <= 0x3FFF0001 */
		t2 = ah * bl + al * bh;						/* 0 <= t2 <= 0xFFFD0002 */
		t3 = al * bl;								/* 0 <= t3 <= 0xFFFE0001 */

		p1 = (t1 & 0xFFFF0000) >> 16;				/* 0 <= p1 <=  0x3FFF */
		p2 = (t2 & 0xFFFF0000) >> 16;				/* 0 <= p2 <=  0xFFFD */
		p3 = (t3 & 0xFFFF0000) >> 16;				/* 0 <= p3 <=  0xFFFE */
		p2 += (t1 & 0x0000FFFF);					/* 0 <= p2 <= 0x1FFFC */
		p3 += (t2 & 0x0000FFFF);					/* 0 <= p3 <= 0x1FFFD */
		p4 =  (t3 & 0x0000FFFF);					/* 0 <= p4 <=  0xFFFF */
		if (p3 > 0x0000FFFF) {
			p3 -= 0x00010000;						/* 0 <= p3 <=  0xFFFF */
			p2++;									/* 0 <= p2 <= 0x1FFFD */
		}
		if (p2 > 0x0000FFFF) {
				/* (t1 & 0x0000FFFF) >= 3,  0 <= t1 <= 0x3FFF0001 ->  0 <= p1 <= 0x3FFE */ 
			p2 -= 0x00010000;						/* 0 <= p2 <=  0xFFFF */
			p1++;									/* 0 <= p1 <=  0x3FFF */
		}
			/* (((p1 * 0x10000 + p2) * 0x10000 + p3) * 0x10000) + p4 = in_a * in_b */

		if (xh == 0) {
			if (p1 != 0 || p2 >= xl)	/* in_a * in_b / in_c >= 0x100000000 */
				return SLIM_INT_MAX;
			t1 = (p2 << 16) + p3;				/* 0 <= t1 <= (xl - 1) * 0x10000 + 0xFFFE = xl * 0x10000 - 2 */
			qh = t1 / xl;						/* 0 <= qh <= 0xFFFF */
			if (qh >= 0x8000)	/* in_a * in_b / in_c >= 0x80000000 */
				return SLIM_INT_MAX;
				/* 0 <= qh < 0x7FFF */
				/* 0 <= t1 % xl = t1 - rh * xl <= xl - 1 */
			t2 = ((t1 - qh * xl) << 16) + p4;	/* 0 <= t2 <= (xl - 1) * 0x10000 + 0xFFFF = xl * 0x10000 - 1 */
			ql = t2 / xl;						/* 0 <= ql <= 0xFFFF */
			r = t2 - ql * xl;					/* 0 <= r <= xl - 1 */
				/*****************************************************************
					in_a * in_b = (p2 * 0x10000 + p3) * 0x10000 + p4
								= t1 * 0x10000 + p4
								= (qh * xl + (t1 - qh * xl)) * 0x10000 + p4
								= qh * 0x10000 * xl + t2
								= qh * 0x10000 * xl + ql * xl + (t2 - ql * xl)
								= (qh * 0x10000 + ql) * xl + t3
								= (qh * 0x10000 + ql) * in_x + r
				*****************************************************************/
		} else {
			t1 = (p1 << 16) + p2;				/* 0 <= t1 <= 0x3FFFFFFF */
			if (t1 >= in_x)
				return SLIM_INT_MAX;	/* in_a * in_b / in_c >= 0x100000000 */

				/* 0 <= t1 < in_x = xh * 0x10000 + xl */
			if (xl == 0) {
				qh = t1 / xh;						/* 0 <= qh <= 0xFFFF ( because of  0 <= t1 < xh * 0x10000) */
				if (qh >= 0x8000)	/* in_a * in_b / in_c >= 0x80000000 */
					return SLIM_INT_MAX;
					/* 0 <= qh < 0x7FFF */
					/* 0 <= t1 % xh = t1 - qh * xh <= xh - 1 */
				t2 = ((t1 - qh * xh) << 16) + p3;	/* 0 <= t1 <= (xh - 1) * 0x10000 + 0xFFFE = xh * 0x10000 - 2 */
				ql = t2 / xh;						/* 0 <= ql <= 0xFFFF */
					/* 0 <= t2 % xh = t2 - ql * xh <= xh - 1 */
				r = ((t2 - ql * xh) << 16) + p4;	/* 0 <= r <= (xh - 1) * 0x10000 + 0xFFFF = in_x - 1 */
				/***************************************************************************************
					in_a * in_b = ((p1 * 0x10000 + p2) * 0x10000 + p3) * 0x10000 + p4
								= (t1 * 0x10000 + p3) * 0x10000 + p4
								= ((qh * xh + (t1 - qh * xh)) * 0x10000 + p3) * 0x10000 + p4
								= (qh * 0x10000 * xh + t2) * 0x10000 + p4
								= (qh * 0x10000 * xh + ql * xh + (t2 - ql * xh)) * 0x10000 + p4
								= (qh * 0x10000 + ql) * xh * 0x10000 + (t2 - ql * xh) * 0x10000 + p4
								= (qh * 0x10000 + ql) * in_x + r
				***************************************************************************************/
			} else {
					/* 0x00010001 <= in_x < 0x7FFFFFFF */
				qh = t1 / (xh + 1);						/* 0 <= qh <= 0xFFFF */
				t2 = ((t1 - qh * (xh + 1)) << 16) + p3;	/* 0 <= t2 <= xh * 0x10000 + 0xFFFF <= 0x7FFFFFFF */
				tt = (0x00010000 - xl) * qh;			/* 0 <= tt <= 0xFFFF * 0xFFFF = 0xFFFE0001 */
				qt = tt / in_x;							/* 0 <= qt <= 0xFFFE0001 / 0x00010001 = 0xFFFD */
				/************************************************************************
				      (p1 * 0x10000 + p2) * 0x10000 + p3
					= t1 * 0x10000 + p3
					= qh * (xh + 1) * 0x10000 + ((t1 - qh * (xh + 1)) * 0x10000 + p3)
					= qh * (in_x + (0x10000 - xl)) + t2
					= qh * in_x + tt + t2
					= (qh + qt) * in_x + (tt - in_x * qt) + t2
				************************************************************************/
				qh += qt;								/* 0 <= qh <= 0x1FFFC */
				t2 += tt - in_x * qt;					/* 0 <= t2 <= 0x7FFFFFFF + (in_x - 1) <= 0xFFFFFFFE */
				qt = t2 / in_x;							/* 0 <= qt <= 0xFFFFFFFE / 0x00010001 = 0xFFFE */
				/********************************************
				      (p1 * 0x10000 + p2) * 0x10000 + p3
					= qh * in_x + t2
					= (qh + qt) * in_x + (t2 - in_x * qt)
				********************************************/
				qh += qt;								/* 0 <= qh <= 0x2FFFA */
				if (qh >= 0x8000)	/* in_a * in_b / in_c >= 0x80000000 */
					return SLIM_INT_MAX;
					/* 0 <= qh <= 0x7FFF */
				t2 -= in_x * qt;						/* 0 <= t2 <= in_x - 1 */
				/*******************************************
				      (p1 * 0x10000 + p2) * 0x10000 + p3
					= qh * in_x + t2
				*******************************************/

				ql = t2 / (xh + 1);						/* 0 <= ql <= 0xFFFF */
				t3 = ((t2 - ql * (xh + 1)) << 16) + p4;	/* 0 <= t3 <= xh * 0x10000 + 0xFFFF <= 0x7FFFFFFF */
				tt = (0x00010000 - xl) * ql;			/* 0 <= tt <= 0xFFFF * 0xFFFF = 0xFFFE0001 */
				qt = tt / in_x;							/* 0 <= qt <= 0xFFFE0001 / 0x00010001 = 0xFFFD */
				/************************************************************************
				      t2 * 0x10000 + p4
					= ql * (xh + 1) * 0x10000 + ((t2 - ql * (xh + 1)) * 0x10000 + p4)
					= ql * (in_x + (0x10000 - xl)) + t3
					= ql * in_x + tt + t3
					= (ql + qt) * in_x + (tt - in_x * qt) + t3
				************************************************************************/
				ql += qt;								/* 0 <= ql <= 0x1FFFC */
				t3 += tt - in_x * qt;					/* 0 <= t3 <= 0x7FFFFFFF + (in_x - 1) <= 0xFFFFFFFE */
				qt = t3 / in_x;							/* 0 <= qt <= 0xFFFFFFFE / 0x00010001 = 0xFFFE */
				/********************************************
				      t2 * 0x10000 + p4
					= ql * in_x + t3
					= (ql + qt) * in_x + (t3 - in_x * qt)
				********************************************/
				ql += qt;								/* 0 <= ql <= 2FFFA */
				r = t3 - in_x * qt;						/* 0 <= r <= in_x - 1 */
				/********************************************
				      t2 * 0x10000 + p4
					= ql * in_x + r
				********************************************/
				/************************************************************************
					in_a * in_b = ((p1 * 0x10000 + p2) * 0x10000 + p3) * 0x10000 + p4
								= (qh * in_x + t2) * 0x10000 + p4
								= qh * 0x10000 * in_x + (t2 * 0x10000 + p4)
								= (qh * 0x10000 + ql) * in_x + r
				************************************************************************/
			}
		}
		q = (qh << 16) + ql;
		if ((r << 1) >= in_x)	/* 0 <= (r << 1) <= (in_x - 1) * 2 <= 0xFFFFFFFD */
			q++;
		if (q > SLIM_INT_MAX)
			return SLIM_INT_MAX;
		return (slim_int)q;
	}
}

slim_int
slim_www_adjust_coord2(slim_int in_a, slim_int in_b, slim_int in_x)
{
	slim_int result;
	slim_bool neg;

	SLIM_ASSERT(in_x != 0);

	if (in_b == in_x)
		return in_a;
	if (in_a == in_x)
		return in_b;

	neg = slim_false;
	if (in_a < 0){
		in_a = (in_a == SLIM_INT_MIN) ? SLIM_INT_MAX : -in_a;
		neg = !neg;
	}
	if (in_b < 0){
		in_b = (in_b == SLIM_INT_MIN) ? SLIM_INT_MAX : -in_b;
		neg = !neg;
	}
	if (in_x < 0){
		in_x = (in_x == SLIM_INT_MIN) ? SLIM_INT_MAX : -in_x;
		neg = !neg;
	}

	result = slim_www_adjust_coord(in_a, in_b, in_x);
	if (neg)
		result = (result == SLIM_INT_MAX) ? SLIM_INT_MIN : -result;
	return result;
}

/* return value: SLIM_COLOR_TRANSPARENT -- caller must neglect this attribute */
TColor
slim_www_read_html_color(slim_char *in_s, slim_int in_len)
{
	THTMLColorInfo *color_info;
	slim_char *t;
		slim_int tlen;
	
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA_HTML
		TColor fcolor;
		slim_char *transparent= slim_memory_alloc(sizeof("transparent"));
		slim_memcpy(transparent, "transparent", sizeof("transparent"));
#else
		slim_int len3, i, j, n[3];
#endif


	if (in_len == 0)
	{
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA_HTML
			slim_memory_free(transparent);
#endif
		return SLIM_COLOR_TRANSPARENT;	/* <font color> or <font color=> or <font color=""> */
	}

	t = in_s; tlen = in_len;
	slim_ss_zapwhite(&t, &tlen);
	color_info = HTMLColorInfo_FindSS(in_s, in_len);
	if (color_info)
	{
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA_HTML
		slim_memory_free(transparent);
#endif
		return color_info->fColor;
	}
		
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA_HTML
	if (slim_strncmp_nocase(transparent, in_s, in_len) == 0)
	{
		slim_memory_free(transparent);
		return (TColor)(SLIM_COLOR_TRANSPARENT + 1); /* slim_layout replaces TRANSPARENT with WHITE  in case of fCanvasBackgroundColor */
	}
	slim_memory_free(transparent);
	if (in_s[0] == SLIM_C('#'))
		SLIM_SS_INC(in_s, in_len);
	
	if (in_len < 4)
		return SLIM_COLOR_BLACK;
			
	fcolor = slim_ss_strtoui(in_s, in_len, slim_nil, slim_nil, 16 );
	if (in_len < 7)
		fcolor |= (SLIM_COLOR_ALPHA_OPAQUE << 24);
			
	return fcolor;
#else

	/* strange algolithm to compute rgb value is based on IE and NS */
	/* eg. <font color=#abcdefabcdef> == <font color=#abefcd>       */
	/*                  *   $   %                     * $ %         */
	if (in_s[0] == SLIM_C('#'))
		SLIM_SS_INC(in_s, in_len);
	if (in_len < 4)
		return SLIM_COLOR_BLACK;
	len3 = SLIM_ROUNDUP(in_len, 3) / 3;
	for (i = 0; i < 3; i++){
		t = in_s; tlen = SLIM_MIN(in_len, len3);
		n[i] = 0;
		for (j = 0; j < 2; j++){
			n[i] *= 16;
			if (tlen > 0 && slim_isxdigit(t[0]))
				n[i] += slim_ctoi(t[0]);
			SLIM_SS_INC(t, tlen);
		}
		if (in_len >= len3)
			SLIM_SS_FORWARD(in_s, in_len, len3);
	}
	return SLIM_COLOR_RGB(n[0], n[1], n[2]);
	
#endif

}

slim_bool
slim_www_get_html_attr(slim_char *in_s, slim_int in_len, slim_char *in_name, slim_split_ss *out_ss)
{
	slim_split_ss ss[SLIM_SPLIT_HTMLATTR_SPLITS];

	slim_www_split_html_attr_first(in_s, in_len, ss);
	while (slim_www_split_html_attr_next(ss)){
		if (slim_ss_istreq_cs(ss[SLIM_SPLIT_HTMLATTR_NAME].s, ss[SLIM_SPLIT_HTMLATTR_NAME].len, in_name)) {
			*out_ss = ss[SLIM_SPLIT_HTMLATTR_VALUE];
			return slim_true;
		}
	}
	return slim_false;
}

void
slim_www_split_html_attr_first(slim_char *in_s, slim_int in_len, slim_split_ss *out_ss)
{
	SLIM_ASSERT(in_len >= 0);
	out_ss->s = in_s; out_ss->len = in_len;
	slim_splbefore_span_ctype(out_ss, SLIM_CLIB_CTYPE_WHITE);	/* skip leading white spaces */
}

slim_bool
slim_www_split_html_attr_next(slim_split_ss *inout_ss)
{
	slim_int errflag, errcode;
	slim_split_ss ss[3];

	ss[0] = inout_ss[0];
	if(ss[0].len < 1)
		return slim_false;
	if(xxMLTokenizer_SplitAttribute(ss, slim_true, SLIM_FLAG_NONE, &errflag, &errcode) != SLIM_TKNZ_E_DETERMINED)
		return slim_false;
	inout_ss[SLIM_SPLIT_HTMLATTR_NAME] = ss[2];
	inout_ss[SLIM_SPLIT_HTMLATTR_VALUE] = ss[1];
	inout_ss[0] = ss[0];
	return slim_true;
}

enum{
	SLIM_WWW_UTIL_CDATA_TYPE_CHAR,
	SLIM_WWW_UTIL_CDATA_TYPE_TSTRING,
	SLIM_WWW_UTIL_CDATA_TYPE_FSTRING,
	SLIM_WWW_UTIL_CDATA_TYPEs
};

static void *
WWWUtil_MakeHTMLCDATAStr(slim_char *in_s, slim_int in_len, TBrowserPane *in_pane, slim_int in_to_chset, slim_int in_from_chset, slim_int in_case, slim_int in_type)
{
	slim_int len;
	TContentParser *parser = slim_nil;
	slim_char *buf;
	TString ts;
	TFixedString fs;

	if(in_pane){
		parser = &in_pane->fNetDocChain.fFirstNetDoc.fContentParserStore.uContentParser;
	}
	len = TContentParser_FormatCDATA(parser, slim_nil, in_s, in_len, in_to_chset, in_from_chset, in_case);
	if(len < 0){
		return slim_nil;
	}
	buf = slim_memory_alloc(len + 1);
	if(!buf)
		return slim_nil;
	len = TContentParser_FormatCDATA(parser, buf, in_s, in_len, in_to_chset, in_from_chset, in_case);
	if(len < 0){
		slim_memory_free(buf);
		return slim_nil;
	}
	buf[len] = 0;

	if(in_type == SLIM_WWW_UTIL_CDATA_TYPE_TSTRING){
		ts = String_NewSS(buf, len + 1);
		slim_memory_free(buf);
		return ts;
	}else if(in_type == SLIM_WWW_UTIL_CDATA_TYPE_FSTRING){
		fs = FixedString_NewSS(buf, len + 1);
		slim_memory_free(buf);
		return fs;
	}else{
		return buf;
	}
}

TFixedString
slim_www_make_html_cdata_fstring(slim_char *in_s, slim_int in_len, TBrowserPane *in_pane, slim_int in_to_chset, slim_int in_from_chset, slim_int in_case)
{
	return (TFixedString)WWWUtil_MakeHTMLCDATAStr(in_s, in_len, in_pane, in_to_chset, in_from_chset, in_case, SLIM_WWW_UTIL_CDATA_TYPE_FSTRING);
}

TString
slim_www_make_html_cdata_string(slim_char *in_s, slim_int in_len, TBrowserPane *in_pane, slim_int in_to_chset, slim_int in_from_chset, slim_int in_case)
{
	return (TString)WWWUtil_MakeHTMLCDATAStr(in_s, in_len, in_pane, in_to_chset, in_from_chset, in_case, SLIM_WWW_UTIL_CDATA_TYPE_TSTRING);
}

slim_char *
slim_www_make_html_cdata_memory(slim_char *in_s, slim_int in_len, TBrowserPane *in_pane, slim_int in_to_chset, slim_int in_from_chset, slim_int in_case)
{
	return (slim_char *)WWWUtil_MakeHTMLCDATAStr(in_s, in_len, in_pane, in_to_chset, in_from_chset, in_case, SLIM_WWW_UTIL_CDATA_TYPE_CHAR);
}

/* throw SLIM_E_OK | SLIM_E_NOMEM | SLIM_E_INVAL */
slim_int
slim_www_make_html_url(TURLString in_base, slim_char *in_s, slim_int in_len, slim_int in_chset,
					   TURLSchemeInfoClass *in_scheme_class, TBrowserPane *in_pane,
					   TURLString *out_url, slim_int *out_charset)
{
	slim_char *cdata;
	slim_int err, len, to_chset;
	TContentParser *parser = slim_nil;
	slim_char *cdata_skiped_quote = slim_nil;
	slim_int len_skiped_quote;
	slim_split_ss temp_ss[3], prev_ss;
	
	if (in_pane)
		parser = &in_pane->fNetDocChain.fFirstNetDoc.fContentParserStore.uContentParser;
	len = TContentParser_FormatCDATA(parser, slim_nil, in_s, in_len, SLIM_CHARSET_UTF_8, in_chset, SLIM_CDATAFMT_CASE_URL);
	if (len < 0)
		return SLIM_E_INVAL;

	cdata = slim_memory_alloc(len); 
	if (!cdata)
		return SLIM_E_NOMEM;

	len = TContentParser_FormatCDATA(parser, cdata, in_s, in_len, SLIM_CHARSET_UTF_8, in_chset, SLIM_CDATAFMT_CASE_URL);
	SLIM_ASSERT(len >= 0);
	
	if (cdata[0] == '\'' || cdata[0] == '"'){
		temp_ss[0].s = prev_ss.s = cdata;
		temp_ss[0].len = prev_ss.len = len;
		if(!Tokenizer_SplitQuotedText(temp_ss)){
			/* unterminated quoted url. skip quotation */
			temp_ss[1] = prev_ss;
			SLIM_SS_INC(temp_ss[1].s, temp_ss[1].len);
		}
		len_skiped_quote = temp_ss[1].len;
		cdata_skiped_quote = slim_memory_alloc(len_skiped_quote); 
		if (!cdata_skiped_quote) {
			slim_memory_free(cdata);
			return SLIM_E_NOMEM;
		}
		slim_memcpy(cdata_skiped_quote, temp_ss[1].s, temp_ss[1].len);
		slim_memory_free(cdata);
		cdata = cdata_skiped_quote;
		len = len_skiped_quote;
	}	
	
	to_chset = (in_pane != slim_nil ? TBrowserPane_OriginalCharSet(in_pane) : in_chset);
	err = slim_www_make_html_url_nocdata(in_base, cdata, len, SLIM_CHARSET_UTF_8, to_chset, in_scheme_class, out_url, out_charset);
	slim_memory_free(cdata);
	return err;
}

slim_int
slim_www_make_html_url_nocdata(TURLString in_base, slim_char *in_s, slim_int in_len,
							   slim_int in_chset, slim_int in_to_chset,
							   TURLSchemeInfoClass *in_scheme_class,
							   TURLString *out_url, slim_int *out_charset)
{
	slim_int to_chset;

	SLIM_ENTER(slim_www_make_html_url_nocdata);

	if (CharSetInfo_GetLangSet(in_to_chset) == SLIM_I18N_LANGSET_UNIVERSAL)
		to_chset = SLIM_CHARSET_UTF_8;
	else
		to_chset = in_to_chset;
	if(to_chset < 0)
		to_chset = SLIM_CHARSET_US_ASCII;
	return URLString_MakeEscapedAbsURL(in_base, in_s, in_len,
		in_chset, to_chset, in_scheme_class, out_url, out_charset);
}

slim_int
slim_www_read_html_input_type(slim_char *in_s, slim_int in_len)
{
	if (in_s == slim_nil)
		return SLIM_PAGEINPUT_TEXT;	/* default is TEXT */
	slim_ss_zapwhite(&in_s, &in_len);
	if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("submit"), 6)) {
		return SLIM_PAGEINPUT_SUBMIT;
	} if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("text"), 4)) {
		return SLIM_PAGEINPUT_TEXT;
	} else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("password"), 8)) {
		return SLIM_PAGEINPUT_PASSWORD;
	} else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("checkbox"), 8)) {
		return SLIM_PAGEINPUT_CHECKBOX;
	} else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("radio"), 5)) {
		return SLIM_PAGEINPUT_RADIO;
	} else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("reset"), 5)) {
		return SLIM_PAGEINPUT_RESET;
	} else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("file"), 4)) {
		return SLIM_PAGEINPUT_FILE;
	} else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("hidden"), 6)) {
		return SLIM_PAGEINPUT_HIDDEN;
	} else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("image"), 5)) {
		return SLIM_PAGEINPUT_IMAGE;
	} else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("button"), 6)) {
		return SLIM_PAGEINPUT_BUTTON;
	} else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("number"), 6)) {
		return SLIM_PAGEINPUT_NUMBER;
	} else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("datetime"), 8)) {
		return SLIM_PAGEINPUT_DATETIME;
	} else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("date"), 4)) {
		return SLIM_PAGEINPUT_DATE;
	} else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("month"), 5)) {
		return SLIM_PAGEINPUT_MONTH;
	} else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("week"), 4)) {
		return SLIM_PAGEINPUT_WEEK;
	} else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("time"), 4)) {
		return SLIM_PAGEINPUT_TIME;
	} else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("datetime-local"), 14)) {
		return SLIM_PAGEINPUT_DATETIME_LOCAL;
	} else {
		return SLIM_PAGEINPUT_TEXT;	/* default is TEXT */
	}
}

slim_int
slim_www_read_html_scrolling(slim_char *in_s, slim_int in_len)
{
	if (in_s == slim_nil)
		return SLIM_LAYOUT_SCROLLING_AUTO;
	slim_ss_zapwhite(&in_s, &in_len);
	if (slim_ss_istreq_cs(in_s, in_len, SLIM_T("yes"))){
		return SLIM_LAYOUT_SCROLLING_YES;
	}else if (slim_ss_istreq_cs(in_s, in_len, SLIM_T("no"))){
		return SLIM_LAYOUT_SCROLLING_NO;
	}else{
		return SLIM_LAYOUT_SCROLLING_AUTO;
	}
}

slim_bool
slim_www_read_html_yesno01(slim_char *in_s, slim_int in_len)
{
	slim_char *t;
	slim_int tlen, n;

	if (in_s == slim_nil)
		return slim_true;
	slim_ss_zapwhite(&in_s, &in_len);
	if (slim_ss_istreq_cs(in_s, in_len, SLIM_T("yes"))){
		return slim_true;
	}else if (slim_ss_istreq_cs(in_s, in_len, SLIM_T("no"))){
		return slim_false;
	}else{
		n = slim_www_ss_atoui(in_s, in_len, &t, &tlen);
		if (in_s != t)
			return (n == 0 ? slim_false : slim_true);
		return slim_true;
	}
}

slim_int
slim_www_read_html_media(TPageDepot *in_depot, slim_char *in_s, slim_int in_len)
{
	TCSSParser *parser;
	slim_int meida_type;
	slim_bool ok;

	parser = &in_depot->fCSSParser;
	SLIM_SPLIT_SS_SET(parser->fSS, in_s, in_len);
	parser->fCharset = TPageOutline_ContentStringCharSet(TPageDepot_PageOutline(in_depot));
	parser->fType = SLIM_CSS_STYLE_TYPE_AUTHOR;

	ok = TCSSParser_ParseMediaQueryList(parser, 0, &meida_type);
	if (ok) {
		return meida_type;
	}
	return 0;
}


/* 
	from HTML4.01

	1. The value is a comma-separated list of entries. For example,
	media="screen, 3d-glasses, print and resolution > 90dpi"
	is mapped to:
	"screen"
	"3d-glasses"
	"print and resolution > 90dpi"

	2.Each entry is truncated just before the first character that isn't a US ASCII letter [a-zA-Z]
	(ISO 10646 hex 41-5a, 61-7a), digit [0-9] (hex 30-39), or hyphen (hex 2d). In the example, this gives:
	"screen"
	"3d-glasses"
	"print"

	3. A case-sensitive match is then made with the set of media types defined above.
	User agents may ignore entries that don't match. In the example we are left with screen and print.
*/
/*slim_int
slim_www_read_html_media(TPageDepot *in_depot, slim_char *in_s, slim_int in_len)
{
	slim_split_ss ss[3];
	TCSSMediaTypeInfo *info;
	slim_int flag;
	slim_bool ok;

	flag = SLIM_FLAG_NONE;
	slim_ss_zapwhite(&in_s, &in_len);
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	while (slim_spltoken_delim(ss, SLIM_T(","))){
		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		ok  = slim_spltoken_delim_ctype(&ss[1], SLIM_CLIB_CTYPE_WHITE);
		if (!ok) {
			continue;
		}
		info = CSSMediaTypeInfo_FindSS(ss[2].s, ss[2].len);
		if (info)
			flag |= SLIM_CSS_MTID2MTFLAG(info->fBase.fID);
	}
	return flag;
}
*/

slim_int
FrameSetSchema_StructSize(slim_int in_cols, slim_int in_rows)
{
	return SLIM_OFFSETOF(TFrameSetSchema, fFrameSchema) + sizeof(TFrameSchema) * (in_cols + in_rows);
}

SLIM_API slim_int
TFrameSetSchema_StructSize(TFrameSetSchema *self)
{
	return FrameSetSchema_StructSize(self->fCols, self->fRows);
}

static void
TFrameSetSchema_AdjustPixelSize(TFrameSetSchema *self, slim_int in_off, slim_int in_len, 
								slim_int in_size, slim_int in_unit, slim_int in_num)
{
	slim_int i, sum, abstract_sum;
	TFrameSchema *frame;

	SLIM_ASSERT(in_num > 0);

	sum = abstract_sum = 0;
	for (i = 0; i < in_len; ++i) {
		frame = &self->fFrameSchema[in_off + i];
		if (frame->fAbstractSizeUnit == in_unit) {
			abstract_sum += frame->fAbstractSize;
			frame->fVirtualPixelSize = slim_www_adjust_coord2(in_size, abstract_sum, in_num) - sum;
			sum += frame->fVirtualPixelSize;
		}
	}
	SLIM_ASSERT(abstract_sum == in_num);
	SLIM_ASSERT(sum == in_size);
}

static void
TFrameSetSchema_SplitEqually(TFrameSetSchema *self, slim_int in_off, slim_int in_len, 
							 slim_int in_size, slim_int in_unit, slim_int in_num)
{
	slim_int i, j, sum;
	TFrameSchema *frame;

	SLIM_ASSERT(in_num > 0);

	j = sum = 0;
	for (i = 0; i < in_len; ++i) {
		frame = &self->fFrameSchema[in_off + i];
		if (frame->fAbstractSizeUnit == in_unit) {
			j++;
			frame->fVirtualPixelSize = slim_www_adjust_coord2(in_size, j, in_num) - sum;
			sum += frame->fVirtualPixelSize;
		}
	}
	SLIM_ASSERT(j == in_num);
}

static void
TFrameSetSchema_ComputePixelSize(TFrameSetSchema *self, slim_int in_size, slim_int in_virtual_size,
								 slim_int in_off, slim_int in_len)
{
	slim_int i, sum, virtual_sum;
	slim_int percent, stars;
	slim_int size, size_pixel, size_percent;
	slim_int num_pixel, num_percent, num_star;
	slim_bool determined;
	TFrameSchema *frame;

	SLIM_ASSERT(in_len > 0);

	if (in_virtual_size > 0) {
		percent = stars = 0;
		size_pixel = size_percent = 0;
		num_pixel = num_percent = num_star = 0;

		for (i = 0; i < in_len; i++) {
			frame = &self->fFrameSchema[in_off + i];
			switch (frame->fAbstractSizeUnit) {
			case SLIM_FRAMESCHEMA_PIXEL:
				frame->fVirtualPixelSize = frame->fAbstractSize;
				size_pixel += frame->fVirtualPixelSize;
				num_pixel++;
				break;
			case SLIM_FRAMESCHEMA_PERCENT:
				frame->fVirtualPixelSize = slim_www_adjust_coord2(in_virtual_size, frame->fAbstractSize, 100);
				size_percent += frame->fVirtualPixelSize;
				percent += frame->fAbstractSize;
				num_percent++;
				break;
			case SLIM_FRAMESCHEMA_STAR:
				frame->fVirtualPixelSize = 0;
				stars += frame->fAbstractSize;
				num_star++;
				break;
			}
		}

		size = size_pixel + size_percent;
		if (size != in_virtual_size) {
			determined = slim_false;

			if (num_star > 0) {
				if (size < in_virtual_size) {
					size = in_virtual_size - size;
					if (stars > 0) {
						TFrameSetSchema_AdjustPixelSize(self, in_off, in_len, size, SLIM_FRAMESCHEMA_STAR, stars);
					} else {
						SLIM_ASSERT(stars == 0);
						TFrameSetSchema_SplitEqually(self, in_off, in_len, size, SLIM_FRAMESCHEMA_STAR, num_star);
					}
					determined = slim_true;
				}
			}

			if (!determined && num_percent > 0) {
				if (size_pixel < in_virtual_size) {
					size = in_virtual_size - size_pixel;
					if (percent > 0) {
						TFrameSetSchema_AdjustPixelSize(self, in_off, in_len, size, SLIM_FRAMESCHEMA_PERCENT, percent);
					} else {
						SLIM_ASSERT(percent == 0);
						TFrameSetSchema_SplitEqually(self, in_off, in_len, size, SLIM_FRAMESCHEMA_PERCENT, num_percent);
					}
					determined = slim_true;
				} else {
					for (i = 0; i < in_len; ++i) {
						frame = &self->fFrameSchema[in_off + i];
						if (frame->fAbstractSizeUnit == SLIM_FRAMESCHEMA_PERCENT) {
							frame->fVirtualPixelSize = 0;
						}
					}
				}
			}

			if (!determined) {
				SLIM_ASSERT(num_pixel > 0);
				if (size_pixel > 0) {
					TFrameSetSchema_AdjustPixelSize(self, in_off, in_len, in_virtual_size, SLIM_FRAMESCHEMA_PIXEL, size_pixel);
				} else {
					SLIM_ASSERT(size_pixel == 0);
					TFrameSetSchema_SplitEqually(self, in_off, in_len, in_virtual_size, SLIM_FRAMESCHEMA_PIXEL, num_pixel);
				}
			}
		}
	} else {
		for (i = 0; i < in_len; i++) {
			frame = &self->fFrameSchema[in_off + i];
			frame->fVirtualPixelSize = 0;
		}
	}

	SLIM_ASSERT(in_virtual_size >= 0);
	if (in_size == in_virtual_size) {
		for (i = 0; i < in_len; i++) {
			frame = &self->fFrameSchema[in_off + i];
			frame->fPixelSize = frame->fVirtualPixelSize;
		}
	} else if (in_virtual_size > 0) {
		sum = virtual_sum = 0;
		for (i = 0; i < in_len; i++) {
			frame = &self->fFrameSchema[in_off + i];
			virtual_sum += frame->fVirtualPixelSize;
			frame->fPixelSize = slim_www_adjust_coord2(virtual_sum, in_size, in_virtual_size) - sum;
			sum += frame->fPixelSize;
		}
	} else {
		sum = 0;
		for (i = 0; i < in_len; i++) {
			frame = &self->fFrameSchema[in_off + i];
			frame->fPixelSize = slim_www_adjust_coord2(in_size, i + 1, in_len) - sum;
			sum += frame->fPixelSize;
		}
	}
}

SLIM_API void
TFrameSetSchema_ToPixelSizeX(TFrameSetSchema *self, slim_int in_width, slim_int in_height,
							 slim_int in_virtual_width, slim_int in_virtual_height)
{
	slim_int w, h;

	if (self->fUsePixelSize)
		return;

	w = self->fBorderSize * (self->fCols - 1);
	h = self->fBorderSize * (self->fRows - 1);
	in_width -= w;
	in_height -= h;
	in_virtual_width -= w;
	in_virtual_height -= h;

	if (in_width < 0)
		in_width = 0;
	if (in_virtual_width < 0)
		in_virtual_width = 0;
	TFrameSetSchema_ComputePixelSize(self, in_width, in_virtual_width, 0, self->fCols);

	if (in_height < 0)
		in_height = 0;
	if (in_virtual_height < 0)
		in_virtual_height = 0;
	TFrameSetSchema_ComputePixelSize(self, in_height, in_virtual_height, self->fCols, self->fRows);
}

SLIM_API slim_bool
TFrameSetSchema_RepartitionX(TFrameSetSchema *self, slim_int in_index, slim_int in_delta,
							 slim_int in_size, slim_int in_virtual_size, slim_bool in_vertical)
{
	TFrameSchema *former, *latter;
	slim_int size;

	if (in_vertical){
		former = &self->fFrameSchema[in_index];
		latter = &self->fFrameSchema[in_index + 1];
	}else{
		former = &self->fFrameSchema[self->fCols + in_index];
		latter = &self->fFrameSchema[self->fCols + in_index + 1];
	}
	if (former->fPixelSize + in_delta <= 0 || latter->fPixelSize - in_delta <= 0)
		return slim_false;
	
	former->fPixelSize += in_delta;
	latter->fPixelSize -= in_delta;
	if (in_size == in_virtual_size) {
		former->fVirtualPixelSize += in_delta;
		latter->fVirtualPixelSize -= in_delta;
	} else {
		if (in_size < 0)
			in_size = 0;
		if (in_virtual_size < 0)
			in_virtual_size = 0;
		if (in_size > in_virtual_size)
			in_virtual_size = in_size;
		size = former->fVirtualPixelSize + latter->fVirtualPixelSize;
		if (in_size > 0)
			former->fVirtualPixelSize = former->fPixelSize * in_virtual_size / in_size;
		else
			former->fVirtualPixelSize = former->fPixelSize / 2;
		latter->fVirtualPixelSize = size - former->fVirtualPixelSize;
	}
	return slim_true;
}

SLIM_API void
TFrameSetSchema_ToAbstractSizeX(TFrameSetSchema *self, slim_int in_size,
								slim_int in_virtual_size, slim_bool in_vertical)
{
	TFrameSchema *frame, *frame_start;
	slim_int i, n;

	if (in_vertical){
		frame_start = &self->fFrameSchema[0];
		n = self->fCols;
	}else{
		frame_start = &self->fFrameSchema[self->fCols];
		n = self->fRows;
	}
	for (i = 0; i < n; i++){
		frame = &frame_start[i];
#if 0
		switch (frame->fAbstractSizeUnit){
		case SLIM_FRAMESCHEMA_PIXEL:
			frame->fAbstractSize = frame->fVirtualPixelSize;
			break;
		case SLIM_FRAMESCHEMA_PERCENT:
			if (in_size != 0)
				frame->fAbstractSize = frame->fVirtualPixelSize * 100 / in_virtual_size;
			break;
		default:
			break;
		}
#else
		frame->fAbstractSize = frame->fVirtualPixelSize;
		frame->fAbstractSizeUnit = SLIM_FRAMESCHEMA_PIXEL;
#endif
	}
}

slim_int
slim_www_parse_html_rows_cols(slim_char *in_s, slim_int in_len, slim_int *out_size, slim_int *out_size_unit)
{
	slim_split_ss ss[2];
	slim_int n, unit, tlen, i;
	slim_char *t;

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	i = 0;
	if (out_size == slim_nil){
		for (;;){
			if (!slim_spltoken_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE_OR_COMMA))
				break;
			i++;
		}
		return i == 0 ? 1 : i;
	}
	for (;;){
		if (!slim_spltoken_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE_OR_COMMA))
			break;
		if (ss[1].len > 0){
			n = slim_www_ss_atoui(ss[1].s, ss[1].len, &t, &tlen);
			if (tlen > 0 && *t == SLIM_C('%')){
				unit = *t;
			}else if (tlen > 0 && *t == SLIM_C('*')){
				unit = *t;
				if (n == 0)
					n = 1;
			}else{
				unit = 0;
			}
		}else{
			n = 1; unit = SLIM_C('*');
		}
		out_size[i] = n;
		out_size_unit[i] = unit;
		i++;
	}
	if (i == 0){
		out_size[i] = 1;
		out_size_unit[i] = SLIM_C('*');
		i++;
	}
	return i;
}



/*
 * check input format
 */

static slim_bool
CType_IsFormat(slim_int c)
{
	switch(c){
	case 'A': case 'a':
	case 'N': case 'n':
	case 'X': case 'x':
	case 'M': case 'm':
		return slim_true;
	default:
		return slim_false;
	}
}

/* Unicode Character Categoryies */
#define	SLIM_UNICODE_OTHER	0x00	/* (Other) */
#define	SLIM_UNICODE_UPPER	0x01	/* (Letter-uppercase, modifier) Lu and Lm */
#define	SLIM_UNICODE_LOWER	0x02	/* (Letter-lowercase, modifier) Ll and Lm */
#define	SLIM_UNICODE_NUMER	0x04	/* (Number-decimal digit) Nd */
#define	SLIM_UNICODE_PUNCT	0x08	/* (Punctuation-connector, dash, open, close, other) Pc, Pd, Ps, Pe, and Po */
#define	SLIM_UNICODE_SYMBO	0x10	/* (Symbol-math, currency, modifier, other) Sm, Sc, Sk, and So */
#define	SLIM_UNICODE_SPACE	0x20	/* Zs */

/* http://www.unicode.org/Public/UNIDATA/UnicodeData.txt (up to 8bit) */
/* (But what if the unicode using over 8 bit ? ) */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_unicode_categories_table[256] =
{	/*  0					1					2					3					4					5					6					7  
		8					9					a					b					c					d					e					f	*/
/*00*/	SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER,	/*00*/ 
/*08*/	SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, 
/*10*/	SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER,	/*10*/
/*18*/	SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, 
/*20*/	SLIM_UNICODE_SPACE, SLIM_UNICODE_PUNCT, SLIM_UNICODE_PUNCT, SLIM_UNICODE_PUNCT, SLIM_UNICODE_SYMBO, SLIM_UNICODE_PUNCT, SLIM_UNICODE_PUNCT, SLIM_UNICODE_PUNCT, /*20*/
/*28*/	SLIM_UNICODE_PUNCT, SLIM_UNICODE_PUNCT, SLIM_UNICODE_PUNCT, SLIM_UNICODE_SYMBO, SLIM_UNICODE_PUNCT, SLIM_UNICODE_PUNCT, SLIM_UNICODE_PUNCT, SLIM_UNICODE_PUNCT,
/*30*/	SLIM_UNICODE_NUMER, SLIM_UNICODE_NUMER, SLIM_UNICODE_NUMER, SLIM_UNICODE_NUMER, SLIM_UNICODE_NUMER, SLIM_UNICODE_NUMER, SLIM_UNICODE_NUMER, SLIM_UNICODE_NUMER, /*30*/
/*38*/	SLIM_UNICODE_NUMER, SLIM_UNICODE_NUMER, SLIM_UNICODE_PUNCT, SLIM_UNICODE_PUNCT, SLIM_UNICODE_SYMBO, SLIM_UNICODE_SYMBO, SLIM_UNICODE_SYMBO, SLIM_UNICODE_PUNCT,
/*40*/	SLIM_UNICODE_PUNCT, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, /*40*/
/*48*/	SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, 
/*50*/	SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, /*50*/
/*58*/	SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_PUNCT, SLIM_UNICODE_PUNCT, SLIM_UNICODE_PUNCT, SLIM_UNICODE_SYMBO, SLIM_UNICODE_PUNCT,
/*60*/	SLIM_UNICODE_SYMBO, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, /*60*/
/*68*/	SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER,
/*70*/	SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, /*70*/
/*78*/	SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_PUNCT, SLIM_UNICODE_SYMBO, SLIM_UNICODE_PUNCT, SLIM_UNICODE_SYMBO, SLIM_UNICODE_OTHER,
/*80*/	SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, /*80*/
/*88*/	SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, 
/*90*/	SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, /*90*/
/*98*/	SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, 
/*a0*/	SLIM_UNICODE_SPACE, SLIM_UNICODE_PUNCT, SLIM_UNICODE_SYMBO, SLIM_UNICODE_SYMBO, SLIM_UNICODE_SYMBO, SLIM_UNICODE_SYMBO, SLIM_UNICODE_SYMBO, SLIM_UNICODE_SYMBO, /*a0*/
/*a8*/	SLIM_UNICODE_SYMBO, SLIM_UNICODE_SYMBO, SLIM_UNICODE_LOWER, SLIM_UNICODE_PUNCT, SLIM_UNICODE_SYMBO, SLIM_UNICODE_OTHER, SLIM_UNICODE_SYMBO, SLIM_UNICODE_SYMBO,
/*b0*/	SLIM_UNICODE_SYMBO, SLIM_UNICODE_SYMBO, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_SYMBO, SLIM_UNICODE_LOWER, SLIM_UNICODE_SYMBO, SLIM_UNICODE_PUNCT, /*b0*/
/*b8*/	SLIM_UNICODE_SYMBO, SLIM_UNICODE_OTHER, SLIM_UNICODE_LOWER, SLIM_UNICODE_PUNCT, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_OTHER, SLIM_UNICODE_PUNCT,
/*c0*/	SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, /*c0*/
/*c8*/	SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER,
/*d0*/	SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_SYMBO, /*d0*/
/*d8*/	SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_UPPER, SLIM_UNICODE_LOWER,
/*e0*/	SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, /*e0*/
/*e8*/	SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, 
/*f0*/	SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_SYMBO, /*f0*/
/*f8*/	SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, SLIM_UNICODE_LOWER, 
};

#define slim_isinputformattype(c, type) (cSlim_unicode_categories_table[c] & (type))

static slim_bool
slim_unicode_ispunct(slim_int in_c)
{
	if (in_c <= 0xff) {
		return slim_isinputformattype(in_c, SLIM_UNICODE_PUNCT);
	} 
	return slim_false;
}

static slim_bool
slim_unicode_isspace(slim_int in_c)
{
	if (in_c <= 0xff) {
		return slim_isinputformattype(in_c, SLIM_UNICODE_SPACE);
	} 
	return slim_false;
}

static slim_bool
slim_unicode_issymbol(slim_int in_c)
{
	if (in_c <= 0xff) {
		return slim_isinputformattype(in_c, SLIM_UNICODE_SYMBO);
	} 
	return slim_false;
}

static slim_bool
slim_unicode_islower(slim_int in_c)
{
	if (in_c <= 0xff) {
		return slim_isinputformattype(in_c, SLIM_UNICODE_LOWER);
	} 
	return slim_false;
}

static slim_bool
slim_unicode_isupper(slim_int in_c)
{
	if (in_c <= 0xff) {
		return slim_isinputformattype(in_c, SLIM_UNICODE_UPPER);
	} 
	return slim_false;
}

static slim_bool
slim_unicode_isnumeric(slim_int in_c)
{
	if (in_c <= 0xff) {
		return slim_isinputformattype(in_c, SLIM_UNICODE_NUMER);
	} 
	return slim_false;
}

static slim_bool
CType_IsFormatted_A(slim_int c)
{
	if (c <= 0xff) {
		return slim_unicode_isupper(c) || slim_unicode_isspace(c) || slim_unicode_issymbol(c) || slim_unicode_ispunct(c);
	} 
	return slim_true;
}

static slim_bool
CType_IsFormatted_a(slim_int c)
{
	if (c <= 0xff) {
		return slim_unicode_islower(c) || slim_unicode_isspace(c) || slim_unicode_issymbol(c) || slim_unicode_ispunct(c);
	}
	return slim_true;
}

static slim_bool
CType_IsFormatted_N(slim_int c)
{
	if (c <= 0xff) {
		return slim_unicode_isnumeric(c) || slim_unicode_isspace(c);
	}
	return slim_true;
}

static slim_bool
CType_IsFormatted_n(slim_int c)
{
	if (c <= 0xff) {
		return slim_unicode_isnumeric(c) || slim_unicode_isspace(c) || slim_unicode_issymbol(c) || slim_unicode_ispunct(c);
	}
	return slim_true;
}

static slim_bool
CType_IsFormatted_X(slim_int c)
{
	if (c <= 0xff) {
		return CType_IsFormatted_A(c) || slim_unicode_isnumeric(c);
	}
	return slim_true;
}

static slim_bool
CType_IsFormatted_x(slim_int c)
{
	if (c <= 0xff) {
		return CType_IsFormatted_a(c) || slim_unicode_isnumeric(c);
	}
	return slim_true;
}

static slim_bool
CType_IsFormatted_Mm(slim_int c)
{
	if (c <= 0xff) {
		return CType_IsFormatted_X(c) || slim_unicode_islower(c);
	}
	return slim_true;
}

slim_int
slim_www_minimum_input_len(slim_char *in_format, slim_int in_format_len)
{
	slim_int limit_len, minimum_len = 0;
	slim_split_ss ss;

	if(!in_format || in_format_len < 1)
		return 0;
	SLIM_SPLIT_SS_SET(ss, in_format, in_format_len);

	while(ss.len > 0){
		for(limit_len = 0; limit_len < ss.len; limit_len++){
			if(!slim_isdigit(ss.s[limit_len]))
				break;
		}
		if( limit_len > 0 && CType_IsFormat(ss.s[limit_len])
			&& ss.len == limit_len + 1 /* must be last item */ ){
			minimum_len += slim_ss_atoui(ss.s, limit_len, slim_nil, slim_nil);
			SLIM_SS_FORWARD(ss.s, ss.len, limit_len + 1);
		}
		else if( ss.s[0] == SLIM_C('*') && CType_IsFormat(ss.s[1])
				 && ss.len == 2 /* must be last item */ ){
			SLIM_SS_FORWARD(ss.s, ss.len, 2);
		}
		else if(CType_IsFormat(ss.s[0])){
			minimum_len++;
			SLIM_SS_INC(ss.s, ss.len);
		}
		else if(ss.s[0] == SLIM_C('\\') && ss.len > 1){
			minimum_len++;
			SLIM_SS_FORWARD(ss.s, ss.len, 2);
		}
		else{ /* invalid */
			minimum_len = -1;
			break;
		}
	}
	return minimum_len;
}

slim_bool
slim_www_check_input_format(TString in_value, slim_char *in_format, slim_int in_format_len, slim_int in_charset)
{
	slim_split_ss format_ss, value_ss;
	slim_bool result = slim_true, any_number = slim_false;
	slim_int format = 0, esc_char = 0;
	slim_int limit_len, len;
	TI18NStringIterator itr;
	TI18NString str;
	TI18NChar ch;
	slim_int ucs2;

	SLIM_STRUCT_UNINITIALIZE(itr);

	if(in_format == slim_nil || in_format_len < 1
		|| slim_ss_istreq_cs(in_format, in_format_len, SLIM_T("*m")) )   /* *m/*M */
			return slim_true;

	SLIM_SPLIT_SS_SET(format_ss, in_format, in_format_len);
	SLIM_SPLIT_SS_SET(value_ss, TString_Locate(in_value), TString_Length(in_value));	

	while(format_ss.len > 0){
		/* format */
		for(limit_len = 0; limit_len < format_ss.len; limit_len++){
			if(!slim_isdigit(format_ss.s[limit_len]))
				break;
		}
		if( limit_len > 0 && CType_IsFormat(format_ss.s[limit_len])
			&& format_ss.len == limit_len + 1 /* must be last item */ ){
			format = format_ss.s[limit_len];
			len = slim_ss_atoui(format_ss.s, limit_len, slim_nil, slim_nil); 		/* the number of characters */
			SLIM_SS_FORWARD(format_ss.s, format_ss.len, limit_len + 1);
		}
		else if( format_ss.s[0] == SLIM_C('*') && CType_IsFormat(format_ss.s[1])
				 && format_ss.len == 2 /* must be last item */ ){
			format = format_ss.s[1];
			len = value_ss.len;										/* the number of bytes */
			SLIM_SS_FORWARD(format_ss.s, format_ss.len, 2);
			any_number = slim_true;
		}
		else if(CType_IsFormat(format_ss.s[0])){
			format = format_ss.s[0];
			len = 1;												/* only one character */
			SLIM_SS_INC(format_ss.s, format_ss.len);
		}
		else if(format_ss.s[0] == SLIM_C('\\') && format_ss.len > 1){
			format = SLIM_C('\\');
			esc_char = format_ss.s[1];
			len = 1;												/* only one charcter */
			SLIM_SS_FORWARD(format_ss.s, format_ss.len, 2);
		}
		else{
			/* Invalid format definition.
			 * To avoid infinite loop, any values are allowed.
			 */
			result = slim_true;
			goto cleanup;
		}

		/* check validity */
		TI18NString_Init(&str, value_ss.s, value_ss.len, in_charset);
		TI18NString_Head(&str, &itr);

		while(itr.fLeadingChars < len){

			if(TI18NStringIterator_IsEnd(&itr)){
				if(!any_number){
					result = slim_false;
				} 
				goto cleanup;
			}

			ch = *TI18NStringIterator_CurChar(&itr);

			if (TI18NChar_Convert(&ch, SLIM_CHARSET_UCS_2BE)) {
				ucs2 = slim_i18n_ucs_ucs2_to_int(&ch);
			} else {
				ucs2 = 0xffff; /* dummy character */
			}

			switch(format){
			case 'A':
				result = CType_IsFormatted_A(ucs2);
				break;
			case 'a':
				result = CType_IsFormatted_a(ucs2);
				break;
			case 'N':
				result = CType_IsFormatted_N(ucs2);
				break;
			case 'n':
				result = CType_IsFormatted_n(ucs2);
				break;
			case 'X':
				result = CType_IsFormatted_X(ucs2);					
				break;
			case 'x':
				result = CType_IsFormatted_x(ucs2);
				break;
			case 'M':  
			case 'm':  
				result = CType_IsFormatted_Mm(ucs2);
				break;
			case '\\':
				result = (ucs2 == esc_char);
				break;
			default:
				result = slim_false;
				break;
			}

			if( !result )
				goto cleanup;	
			TI18NStringIterator_Next(&itr);
		}
		SLIM_SS_FORWARD(value_ss.s, value_ss.len, itr.fOffset);
	}
	
	ch = *TI18NStringIterator_CurChar(&itr);				/* double-check for too long input value */

	if(!any_number && value_ss.len > 0 && ch.fBytes != 0)	/* too long input value */
		result = slim_false;

cleanup:
	TString_Unlocate(in_value);
	return result;
}

/* NOTE: for testing visit these URLs; http://157.78.66.229/~miula/test/meta_refresh{1,2,3}.html */

slim_bool
slim_www_parse_refresh(slim_split_ss *in_ss, slim_int *out_interval, slim_split_ss *out_url)
{
	slim_int time;
	slim_split_ss ss[3], prev_ss;

	SLIM_SPLIT_SS_SET(*out_url, slim_nil, 0);
	*out_interval = -1;

	ss[1] = *in_ss;

	/* interval (second) */
	slim_ss_skipwhite(&ss[1].s, &ss[1].len);
	time = slim_www_ss_atoui(ss[1].s, ss[1].len, &ss[0].s, &ss[0].len) * 1000;
	if(ss[0].s == ss[1].s){
		/* no number */
		return slim_false;
	}
	*out_interval = time;

	if(ss[0].len > 0 && ss[0].s[0] == SLIM_C('.')){
		/* skip fraction */
		SLIM_SS_INC(ss[0].s, ss[0].len);
		slim_splbefore_span_ctype(ss, SLIM_CLIB_CTYPE_DIGIT);
	}

	/* url */
	slim_splbefore_span(ss, SLIM_T("\t\n\r ;"));
	slim_splbefore_span(ss, SLIM_T("\t\n\r ,"));
	if (ss[0].len > 0 && slim_ss_iprefix_ss(ss[0].s, ss[0].len, SLIM_SS("url"))){
		SLIM_SS_FORWARD(ss[0].s, ss[0].len, 3);
		if(xxMLTokenizer_SplitAfterEq(ss) && ss[0].len > 0){
			if (ss[0].s[0] == '\'' || ss[0].s[0] == '"'){
				prev_ss = ss[0];
				if(!Tokenizer_SplitQuotedText(ss)){
					/* unterminated quoted url. skip quotation */
					ss[1] = prev_ss;
					SLIM_SS_INC(ss[1].s, ss[1].len);
				}
				ss[0] = ss[1];
			}
			*out_url = ss[0];
		}
	}
	return slim_true;
}

slim_bool
slim_www_check_script_type(slim_char *in_s, slim_int in_len, slim_bool in_type)
{
	if (in_type) {
		/* type attribute, check media-type and skip "x-" in subtype */
		if (slim_ss_iprefix_ss(in_s, in_len, SLIM_T("text/"), 5)) {
			in_s += 5; in_len -= 5;
		} else if (slim_ss_iprefix_ss(in_s, in_len, SLIM_T("application/"), 12)) {
			in_s += 12; in_len -= 12;
		} else {
			return slim_false;
		}
		if (slim_ss_iprefix_ss(in_s, in_len, SLIM_T("x-"), 2)) {
			in_s += 2; in_len -= 2;
		}
	}	/* else, language attribute */

	if (slim_ss_iprefix_ss(in_s, in_len, SLIM_T("javascript"), 10) ||	/* "JavaScript1.5" is valid */
		slim_ss_istreq_ss(in_s, in_len, SLIM_T("jscript"), 7) ||
		slim_ss_istreq_ss(in_s, in_len, SLIM_T("ecmascript"), 10) ||
		slim_ss_istreq_ss(in_s, in_len, SLIM_T("livescript"), 10))
		return slim_true;
	return slim_false;
}

slim_bool
slim_www_register_script_listener(TNetDoc *in_netdoc, slim_pix in_outline_pix)
{
	slim_int script_off, script_len, event_type;
	slim_pix register_pix, event_target_pix, attr_pix;
	slim_bool result;
	TPageDepot *depot;
	THTMLElementInfo *info;
	TOutlineNameID *id;
	TOutlineAttributesReader reader;
	TOutlineItem *item;
	TPageOutline *outline = &in_netdoc->fPageOutline;
	slim_char *s;
	TString script;
	slim_int charset;

	item = TPageOutline_LocateItem(outline, in_outline_pix);
	info = TOutlineItem_GetHTMLElementInfo(item);
	attr_pix = item->uElement.fAttrPix;
	register_pix = (info->fFlag & SLIM_HTELEM_PARSER_ADDSCRIPTTOROOT) ? TPageOutline_Root(outline) : in_outline_pix;
	TPageOutline_UnlocateItem(outline, in_outline_pix);

	depot = slim_nil;
	event_target_pix = slim_pix_nil;
	result = slim_true;
	TOutlineAttributesReader_Start(&reader, outline, attr_pix);
	while (TOutlineAttributesReader_Next(&reader, &id, slim_nil, &script_len)) {
		script_off = reader.fValue.s - reader.fContentString; /* Ugh!: dirty */
		if (script_off < 0)
			continue;
		event_type = THTMLElementInfo_AttrInfoAcceptEventType(info, TOutlineNameID_ToHTMLAttrInfo(id));
		if (event_type == SLIM_PAGEEVENT_TYPEID_NONE)
			continue;
		if (event_target_pix == slim_pix_nil) {
			if (!TNetDoc_OutlineEventTarget(in_netdoc, register_pix, &depot, &event_target_pix)) {
				result = slim_false;
				break;
			}
			if (event_target_pix == slim_pix_nil || depot == slim_nil) {
				result = slim_false;
				break;
			}
		}
		s = TPageOutline_LockContentString(outline, script_off);
		charset = TPageOutline_ContentStringCharSet(outline);
		script = slim_www_make_html_cdata_string(s, script_len, depot->fPane,
			charset, charset,
			SLIM_CDATAFMT_CASE_SCRIPT);
		TPageOutline_UnlockContentString(outline);
		if (!script) {
			result = slim_false;
			break;
		}
		s = TString_Lock(script);
		if (TPageDepot_ReplaceScriptListener(depot, event_target_pix, event_type,
											 (slim_opaque)slim_nil, s, slim_strlen(s)) == slim_pix_nil) {
			result = slim_false;
		}
		TString_Unlock(script);
		TString_Delete(script);
		if (!result)
			break;
	}
	TOutlineAttributesReader_End(&reader);
	return result;
}

slim_int
slim_www_read_valign(slim_char *in_s, slim_int in_len)
{
	slim_int align;

	if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("middle"), 6)
	    || slim_ss_istreq_ss(in_s, in_len, SLIM_T("absmiddle"), 9)){
		align = SLIM_STYLE_ENUM_MIDDLE;
	}else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("top"), 3)){
		align = SLIM_STYLE_ENUM_TOP;
	}else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("texttop"), 7)){
		align = SLIM_STYLE_ENUM_TEXT_TOP;
	}else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("bottom"), 6)){
		align = SLIM_STYLE_ENUM_BOTTOM;
	}else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("absbottom"), 9)){
		align = SLIM_STYLE_ENUM_TEXT_BOTTOM;
	}else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("baseline"), 8)){
		align = SLIM_STYLE_ENUM_BASELINE;
	}else{
		align = SLIM_STYLE_ENUM_ANON;
	}
	return align;
}

slim_int
slim_www_read_alignX(slim_char *in_s, slim_int in_len, slim_bool in_block)
{
	slim_int align;

	if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("left"), 4)){
		align = in_block ? SLIM_STYLE_ENUM_X_LEFT : SLIM_STYLE_ENUM_LEFT;
	}else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("right"), 5)){
		align = in_block ? SLIM_STYLE_ENUM_X_RIGHT : SLIM_STYLE_ENUM_RIGHT;
	}else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("center"), 6)){
		align = in_block ? SLIM_STYLE_ENUM_X_CENTER : SLIM_STYLE_ENUM_CENTER;
	}else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("justify"), 7)){
		align = SLIM_STYLE_ENUM_JUSTIFY;
	}else{
		align = SLIM_STYLE_ENUM_ANON;
	}
	return align;
}

slim_int
slim_www_style_to_aws_mode(slim_int in_direction, slim_int in_unicode_bidi)
{
	slim_int mode;

	if (in_direction == SLIM_STYLE_ENUM_RTL)
		mode = SLIM_AWS_TEXT_DIRECTION_RTL;
	else
		mode = SLIM_AWS_TEXT_DIRECTION_LTR;

	switch (in_unicode_bidi) {
	case SLIM_STYLE_ENUM_EMBED:
		mode |= SLIM_AWS_TEXT_BIDI_EMBED;
		break;
	case SLIM_STYLE_ENUM_BIDI_OVERRIDE:
		mode |= SLIM_AWS_TEXT_BIDI_OVERRIDE;
		break;
	default:
		mode |= SLIM_AWS_TEXT_BIDI_NORMAL;
		break;
	}

	return mode;
}

TCharSetInfo *
slim_www_read_accept_charset(slim_char *in_s, slim_int in_len, slim_int in_arch_charset)
{
	slim_split_ss ss[2];
	TCharSetInfo *charset_info;

	/* archtecture charset is best choice, otherwise, use the first acceptable charset */
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	while (slim_spltoken_delim(ss, SLIM_T(" ,"))) {
		charset_info = CharSetInfo_Find(ss[1].s, ss[1].len);
		if (charset_info) {
			if (charset_info->fBase.fID == in_arch_charset) {
				/* if arch charset, use it */
				return charset_info;
			}
		}
	}
	/* again */
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	while (slim_spltoken_delim(ss, SLIM_T(" ,"))) {
		charset_info = CharSetInfo_Find(ss[1].s, ss[1].len);
		if (charset_info)
			return charset_info;
	}
	return slim_nil;
}

slim_int
slim_www_read_clear(slim_char *in_s, slim_int in_len)
{
	slim_int clear;

	if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("left"), 4)){
		clear = SLIM_STYLE_ENUM_LEFT;
	}else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("right"), 5)){
		clear = SLIM_STYLE_ENUM_RIGHT;
	}else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("all"), 3)){
		clear = SLIM_STYLE_ENUM_BOTH;
	}else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("both"), 4)){
		clear = SLIM_STYLE_ENUM_BOTH;
	}else if (slim_ss_istreq_ss(in_s, in_len, SLIM_T("none"), 4)){
		clear = SLIM_STYLE_ENUM_NONE;
	}else{
		clear = SLIM_STYLE_ENUM_ANON;
	}
	return clear;
}

#ifdef SLIM_CONFIG_USE_XML

/* XMLDocument */

static slim_bool
TXHRParser_Start(TContentParser *base, TContentParserClass *in_class,
				 TContent in_content, TNetDoc *in_netdoc,
				 TPageOutline *in_outline, slim_bool in_restart)
{
	TXMLContentParser *self = (TXMLContentParser *)base;
	/* XML can use DOM and DOMXHTML methods */
	in_netdoc->fFlag |= (SLIM_NETDOC_DOM_SUPPORTED | SLIM_NETDOC_DOMXHTML_SUPPORTED);
	if (!TXMLContentParser_Initialize(base, in_class, in_content, SLIM_xxMLSCHEMA_UNKNOWN))
		return slim_false;
	self->fEntityFlag |= SLIM_XMLCNTPARSER_USE_HTMLENTITIES;
	if (!TXMLContentParser_OpenDocument(self, SLIM_MIME_TEXT_XML))
		return slim_false;
	return slim_true;
}

static TxxMLSchema *
TXHRParser_SelectDefaultSchema(TContentParser *base, slim_int in_ml_id, TxxMLSchema *in_schema)
{
	TxxMLSchema *schema;

	schema = TContentParser_FindInfoByID(base, in_ml_id)->fDefaultSchema;
	return schema;
}

static slim_int
TXHRParser_NotifyStartElement(TXMLContentParser *self, slim_pix in_parent_pix,
							  TOutlineNameID *in_nameid,
							  slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix,
							  slim_pix in_attr_pix, slim_int in_offset)
{
	slim_pix pix;

	pix = TPageOutline_AppendXMLElement(self->fBase.fPageOutline, in_parent_pix, in_nameid, in_namespaceURI, in_prefix, in_attr_pix, in_offset);
	if (pix == slim_pix_nil)
		return SLIM_TKHNDL_E_NOMEM;
	self->fCurrentElement = pix;
	self->fElementsDepth++;
	return SLIM_TKHNDL_E_OK;
}

static slim_int
TXHRContentParser_HandleFatalError(TXMLErrorHandler *in_self, TSAXParseException *in_e)
{
	TXMLContentParser *self = (TXMLContentParser *)in_self->fUserData;

	TContentParser_Abort(&self->fBase);
	self->fFlag |= SLIM_XMLCNTPARSER_FLAG_ERR_SYNTAX;
	return SLIM_TKHNDL_E_OK;
}

static void
XHRParser_Initialize(TXHRParserClass *in_class, TURLSchemeInfoClass *in_scheme_class,
					 TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class,
					 TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time,
					 TTextXMLReaderClass *in_textxmlreader)
{
	XMLContentParser_Initialize(&in_class->fBase, in_scheme_class,
		in_cdatafmt_class, in_dtmn_class, in_schema_store, in_max_stay_time, in_textxmlreader);
	in_class->fBase.fBase.fStartProc = TXHRParser_Start;
	in_class->fBase.fBase.fSelectDefaultSchema = TXHRParser_SelectDefaultSchema;
	in_class->fBase.fNotifyStartElementProc = TXHRParser_NotifyStartElement;

	/* inhibit post sax error */
	in_class->fBase.fErrorHandlerClass.fFatalError = TXHRContentParser_HandleFatalError;
}

static void
XHRParser_Finalize(TXHRParserClass *in_class)
{
	XMLContentParser_Finalize(&in_class->fBase);
}

static slim_bool
XHRPageMaker_NotifyStart(TNetDoc *in_netdoc)
{
	return slim_true;
}

static slim_int
XHRPageMaker_ItemSize(slim_int in_outline_item_type, TOutlineNameID *in_nameid, slim_int in_default_size)
{
	return in_default_size;
}

static void
XHRPageMaker_InitNetDocProcessor(TNetDocProcessorClass *in_class)
{
	in_class->fStartProc = XHRPageMaker_NotifyStart;
	in_class->fItemSizeProc = XHRPageMaker_ItemSize;
}

static void
XHRDocument_Initialize(TXHRDocumentClass *in_class, TBrowser *in_browser)
{
	NetDoc_Initialize(&in_class->fNetDocClass, slim_nil, 0, in_browser,
		&in_browser->fPageOutlineClass, &in_browser->fContentClass, &in_browser->fContentDeterminerClass);
	NetDocChain_Initialize(&in_class->fNetDocChainClass, &in_class->fNetDocClass);
	XHRPageMaker_InitNetDocProcessor(&in_class->fNetDocProcessorClass);
	XHRParser_Initialize(&in_class->fXHRParserClass, &in_browser->fURLSchemeInfoClass,
		&in_browser->fCDATAFormatterClass, &in_browser->fContentDeterminerClass, &in_browser->fSchemaStore,
		&in_browser->fPref.fContentParserMaxStayTime, &in_browser->fTextXMLReaderClass);
	in_class->fNetDocEvaluator.fNetDocProcessorClass = &in_class->fNetDocProcessorClass;
	in_class->fNetDocEvaluator.fContentParserClass = &in_class->fXHRParserClass.fBase.fBase;
}

static void
XHRDocument_Finalize(TXHRDocumentClass *in_class)
{
	XHRParser_Finalize(&in_class->fXHRParserClass);
	NetDocChain_Finalize(&in_class->fNetDocChainClass);
	NetDoc_Finalize(&in_class->fNetDocClass);
}

void
TXHRDocument_Initialize(TXHRDocument *self, TBrowser *in_browser)
{
	slim_memset(self, 0, sizeof(TXHRDocument));
	XHRDocument_Initialize(&self->fClass, in_browser);
	TNetDocChain_Initialize(&self->fNetDocChain, &self->fClass.fNetDocChainClass);
}

void
TXHRDocument_Finalize(TXHRDocument *self)
{
	TNetDocChain_Tidy(&self->fNetDocChain);
	TNetDocChain_Finalize(&self->fNetDocChain);
	XHRDocument_Finalize(&self->fClass);
	if (self->fContent) {
		TContent_Abort(self->fContent);
		TContent_Close(self->fContent);
		self->fContent = slim_nil;
	}
}

static slim_int
TDOMXMLParser_Progress(TContentParser *in_self)
{
	return SLIM_POLL_DONE;
}

/* create root document and root element */
slim_int
TXHRDocument_StartNS(TXHRDocument *self, slim_split_ss *in_uri, slim_split_ss *in_prefix,
	slim_split_ss *in_localname, slim_int in_charset)
{
	TContentClass *content_class;
	TURLString url;
	TContent content;
	slim_int err;
	slim_bool ok;
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix pix;

	url = URLString_NewSS(SLIM_T("about:blank"), 11);
	if (!url) {
		return SLIM_E_NOMEM;
	}
	content_class = self->fClass.fNetDocClass.fContentClass;
	err = Content_OpenDocumentWrite(content_class, url, SLIM_MIME_TEXT_XML, in_charset, SLIM_CONTENT_BY_SCRIPT, &content);
	TURLString_Delete(url);
	if (err != SLIM_E_OK) {
		return SLIM_E_NOMEM;
	}
	ok = TContent_DocumentWrite(content, SLIM_T("<?xml version=\"1.0\" encoding=\"utf-8\"?>"), 38);
	ok = ok && TContent_DocumentWrite(content, SLIM_T("<dummy></dummy>"), 15);
	TContent_CloseDocumentWrite(content);
	if (!ok) {
		TContent_Close(content);
		return SLIM_E_NOMEM;
	}
	SLIM_ASSERT(self->fContent == slim_nil);
	self->fContent = content;
	self->fClass.fXHRParserClass.fBase.fBase.fProgressProc = TDOMXMLParser_Progress;
	if (!TNetDocChain_Start(&self->fNetDocChain, self->fContent, &self->fClass.fNetDocEvaluator)) {
		return SLIM_E_NOMEM;
	}
	TNetDocChain_Abort(&self->fNetDocChain);

	if (in_localname->len == 0) {
		return SLIM_E_OK;
	}

	netdoc = TXHRDocument_NetDoc(self);
	err = TNetDoc_CreateElementNS(netdoc, in_uri, in_prefix, in_localname, in_charset, &pix);
	if (err != SLIM_E_OK) {
		return err;
	}
	outline = TNetDoc_PageOutline(netdoc);
	TPageOutline_ChainChildLast(outline, TPageOutline_Root(outline), pix);
	return SLIM_E_OK;

}

TXHRDocument *
XHRDocument_New(TBrowser *in_browser)
{
	TXHRDocument *self;

	self = slim_memory_alloc(sizeof(TXHRDocument));
	if (!self)
		return slim_nil;
	TXHRDocument_Initialize(self, in_browser);
	return self;
}

void
TXHRDocument_Delete(TXHRDocument *self)
{
	TXHRDocument_Finalize(self);
	slim_memory_free(self);
}

#ifdef STB_PATCHES_199
void
TXHRDocument_ClearContent(TXHRDocument *self)
{
	iTContent *iself;
	TContentSpec spec;
	
	SLIM_ASSERT(self->fContent == slim_nil);
	
	TXHRDocument_Finalize(self);
	if (self->fContent)
	{
		
		iself = TContent_Lock(self->fContent);
		spec = iself->fContentSpec;
		
		if (spec) {
			slim_memory_free(spec);
			iself->fContentSpec = slim_nil;
		}
		
		TContent_Unlock(self->fContent);
		
	}
	
}
#endif

void
TXHRDocument_SetContent(TXHRDocument *self, TContent in_content)
{
	SLIM_ASSERT(self->fContent == slim_nil);
	self->fContent = in_content;
}

slim_bool
TXHRDocument_Start(TXHRDocument *self)
{
	SLIM_ASSERT(self->fContent != slim_nil);
	return TNetDocChain_Start(&self->fNetDocChain, self->fContent, &self->fClass.fNetDocEvaluator);
}

slim_int
TXHRDocument_Progress(TXHRDocument *self, slim_int *inout_sleep)
{
	return TNetDocChain_Progress(&self->fNetDocChain, inout_sleep);
}

#endif /*  SLIM_CONFIG_USE_XML */

SLIM_API slim_bool
slim_www_is_script_token(slim_int in_token)
{
	if (in_token >= SLIM_INPUTMODE_SCRIPT_ARABIC && in_token <= SLIM_INPUTMODE_SCRIPT_YI) {
		return slim_true;
	} else {
		return slim_false;
	}
}

SLIM_API slim_int
slim_www_read_input_token(slim_char *in_s, slim_int in_len, slim_int *out_token, slim_char **out_uri_s, slim_int *out_uri_len)
{
	TInputModeInfo *info;
	slim_split_ss ss[2], tss[2];

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	while (slim_spltoken_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE)) {
		info = InputModeInfo_CaseFindSS(ss[1].s, ss[1].len);
		if (info != slim_nil) {
			*out_token = info->fBase.fID;
			return ss[0].s - in_s;
		}
		tss[0] = ss[1];
		if (slim_splbefore_char(tss, SLIM_C(':'))) {
			*out_token = SLIM_INPUTMODE_URI;
			*out_uri_s = ss[1].s;
			*out_uri_len = ss[1].len;
			return ss[0].s - in_s;
		}
	}
	*out_token = SLIM_INPUTMODE_UNKNOWN;
	return 0;
}

slim_int
slim_www_parse_script_mime_x(slim_char *in_s, slim_int in_len, slim_bool in_mime_check, slim_char **out_charset, slim_int *out_charset_len)
{
	slim_char *t;
	slim_int tlen;
	slim_split_ss ss[3];
	slim_bool charset_found;
	slim_bool supported;
	slim_bool strict;

	if (in_len == 0) {
		return SLIM_SCRIPT_MIME_NOT_SCRIPT;
	}
	charset_found = slim_false;
	if (out_charset != slim_nil) {
		*out_charset = slim_nil;
	}
	if (out_charset_len != slim_nil) {
		*out_charset_len = 0;
	}
	t = in_s;
	tlen = in_len;
	slim_ss_zapwhite(&t, &tlen);
	SLIM_SPLIT_SS_SET(ss[0], t, tlen);
	slim_splbefore_char(ss, SLIM_C(';'));
	slim_ss_zapwhite(&ss[1].s, &ss[1].len);
	if (in_mime_check) {
		supported = slim_www_check_script_type(ss[1].s, ss[1].len, slim_true);
		if (!supported) {
			return SLIM_SCRIPT_MIME_NOT_SCRIPT;
		}
	}
	strict = slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_TKNAM_MIME_application_ecmascript, SLIM_TKLEN_MIME_application_ecmascript);

	if (!strict && out_charset == slim_nil && out_charset_len == slim_nil) {
		return SLIM_SCRIPT_MIME_LOOSE;
	}
	while (slim_spltoken_delim(ss, SLIM_T(";"))) {
		if (!slim_splboth_char(&ss[1], SLIM_C('='))) {
			if (strict) {
				return SLIM_SCRIPT_MIME_PARAM_ERROR;
			} else {
				continue;
			}
		}
		slim_ss_zapwhite(&ss[2].s, &ss[2].len);
		if (!slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("charset"), 7)) {
			if (strict) {
				return SLIM_SCRIPT_MIME_PARAM_ERROR;
			} else {
				continue;
			}
		}
		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		slim_ss_zapdquote(&ss[1].s, &ss[1].len);
		if (out_charset != slim_nil && out_charset_len != slim_nil) {
			if (!charset_found) {
				charset_found = slim_true;
				*out_charset = ss[1].s;
				*out_charset_len = ss[1].len;
			}
		}
	}
	if (strict) {
		return SLIM_SCRIPT_MIME_STRICT;
	} else {
		return SLIM_SCRIPT_MIME_LOOSE;
	}
}

void
TDrawTextInfo_Initialize(TDrawTextInfo *self, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_w, slim_int in_h,
								slim_int in_mode, slim_int in_letterspacing, slim_int in_wordspacing, TAWSFont in_font, TColor in_color)
{
	slim_memset(self, 0, sizeof(TDrawTextInfo));
	self->fCharSet = in_charset;
	self->fX = in_x;
	self->fY = in_y;
	self->fWidth = in_w;
	self->fHeight = in_h;
	self->fMode = in_mode;
	self->fLetterSpacing = in_letterspacing;
	self->fWordSpacing = in_wordspacing;
	self->fFont = in_font;
	self->fColor = in_color;
}

