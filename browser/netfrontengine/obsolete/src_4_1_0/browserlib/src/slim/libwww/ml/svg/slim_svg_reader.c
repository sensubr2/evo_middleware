/*
	slim_svg_reader.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/private/www/ml/svg/svgbase.h>
#include <slim/private/www/ml/svg/svgread.h>
#include <slim/private/www/ml/svg/svgkw.h>
#include <slim/private/www/ml/svg/svgtypes.h>
#include <slim/private/token/htcl.h> /* for HTMLColorInfo */

#ifdef  SLIM_CONFIG_USE_SVG

#define SLIM_SVG_C_BRA      SLIM_C('(')
#define SLIM_SVG_C_KET      SLIM_C(')')
#define SLIM_SVG_T_COMMAWSP SLIM_T(", \r\t\n")

static slim_int
slim_svg_eat_positive_int(slim_char* in_s, slim_int in_len, slim_int* out_num)
{
	slim_int res, i;
	slim_int limit = SLIM_INT_MAX/10;

	res = 0;
	for (i=0; i<in_len; i++) {
		if (!slim_isdigit(in_s[i])) { break; }
		res = res*10 + (in_s[i] - SLIM_C('0'));
		if (limit < res) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_OVERFLOW;
		}
	}

	*out_num = res;
	return i;
}

#define  SLIM_SVG_READ_FXP_FRAC_LEN       4
#define  SLIM_SVG_READ_FXP_FRAC_SCALE 10000 /* must be 10^len */

struct TFracHolder_ {
	slim_int fSign;
	slim_int fIntg;
	slim_int fFrac;
	slim_int fFracLen;
};
typedef struct TFracHolder_ TFracHolder;


#define SLIM_SVG_FXP_INT_MAX (SLIM_INT_MAX/512)

static slim_int
slim_svg_read_frac(slim_char* in_s, slim_int in_len, slim_int in_flen_limit, TFracHolder* out_fh);

static slim_int
slim_svg_read_frac_e(slim_char* in_s, slim_int in_len, slim_int in_flen_limit, TFracHolder* out_fh)
{
#if 0
	SLIM_SVG_TRACE();
	out_fh->fFrac = out_fh->fFracLen = out_fh->fIntg = 0;
	return SLIM_SVG_E_NOTSUPPORT;
#else
	slim_fxp fe;
	slim_int fe_of;
	slim_int e, i;
	slim_int  err;
	slim_bool ok;
	slim_split_ss ss[2];
	TFracHolder fh;

	ss[0].s   = in_s;
	ss[0].len = in_len;
	
	ok = slim_splboth_delim(ss, SLIM_T("Ee"));
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	/* read number part */
	err = slim_svg_read_frac(ss[1].s, ss[1].len, in_flen_limit, &fh);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}
	
	/* normalize frac part to length=5 */
	SLIM_ASSERT(fh.fFracLen <= 5);
	while (fh.fFracLen < 5) {
			fh.fFrac *= 10;
			fh.fFracLen++;
	}
	SLIM_ASSERT(fh.fFracLen == 5);

	/* read exp part */
	err = slim_svg_read_number(ss[0].s, ss[0].len, &fe, &fe_of);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	e = SLIM_FXP_INT(fe);
#if 0
	if (0 == e) {
		out_fh->fFracLen = 0;
		out_fh->fFrac    = 0;
		out_fh->fIntg    = 1;
		return SLIM_E_OK;
	}
#endif

	if (0 < e) {
		/* digit based left shift */
		for (i=0; i<e; ++i) {

			if (SLIM_INT_MAX/10 <= fh.fIntg) {
				SLIM_SVG_TRACE();
				return SLIM_SVG_E_OVERFLOW;
			}

			fh.fIntg = (fh.fIntg)*10 + fh.fFrac/10000; /* 10000 : 5 digit */
			fh.fFrac -= fh.fFrac/10000 * 10000;
			fh.fFrac *= 10;
		}
	} else {
		/* digit based right shift */
		for (i=0; i<(-e); ++i) {
			fh.fFrac = fh.fFrac/10 + (fh.fIntg%10)*10000;
			fh.fIntg = fh.fIntg/10;
		}
	}

	*out_fh = fh;
	return SLIM_E_OK;
#endif
}

static slim_bool
slim_svg_read_frac_has_e(slim_char *in_s, slim_int in_len)
{
	for (; 0 < in_len; in_s++, in_len--)
		if (slim_tolower(*in_s) == SLIM_C('e'))
			return slim_true;
	return slim_false;
}

static slim_int
slim_svg_read_frac(slim_char* in_s, slim_int in_len, slim_int in_flen_limit, TFracHolder* out_fh)
{
	slim_split_ss ss;
	slim_int len;

	ss.s   = in_s;
	ss.len = in_len;

	if (0 == ss.len) { return SLIM_E_INVAL; /* empty string */ }

	if (slim_svg_read_frac_has_e(in_s, in_len))
		return slim_svg_read_frac_e(in_s, in_len, in_flen_limit, out_fh);

	/*
     * determine sign 
	 */
	switch (ss.s[0]) {
	case SLIM_C('-'):
		out_fh->fSign = -1;
		SLIM_SS_INC(ss.s, ss.len);
		break;
	case SLIM_C('+'):
		out_fh->fSign =  1;
		SLIM_SS_INC(ss.s, ss.len);
		break;
	default:
		out_fh->fSign =  1;
		break;
	}

	if (ss.len <= 0) {
		/* only "+" or "-" */
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL; 
	}

	/*
     * read integer part 
     */
	len = slim_svg_eat_positive_int(ss.s, ss.len, &(out_fh->fIntg));

	if (len <= 0) {
		if (len < 0) {
			SLIM_SVG_TRACE();
			return len; /* error */
		} else { /* 0 == len */
			if (SLIM_C('.') == ss.s[0]) { /* no integer part given */
				out_fh->fIntg = 0;
			} else {
				SLIM_SVG_TRACE();
				return SLIM_E_INVAL;
			}
		}
	}

	SLIM_SS_FORWARD(ss.s, ss.len, len);

	if (ss.len == 0) { /* no fractional part */
		out_fh->fFrac    = 0;
		out_fh->fFracLen = 0;
		return SLIM_E_OK;
	}

	SLIM_ASSERT(0 < ss.len);

	/*
     * skip colon
     */
	if (ss.s[0] != SLIM_C('.')) {
		/* require '.' and one or more digit. */
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL; 
	}

	SLIM_ASSERT(SLIM_C('.') == ss.s[0]);
	SLIM_SS_INC(ss.s, ss.len); /* skip '.' */

	/*
     * read fractional part 
     */
	len = slim_svg_eat_positive_int(ss.s, SLIM_MIN(ss.len, in_flen_limit), &(out_fh->fFrac));
	if (len < 0) { return len; }

	out_fh->fFracLen = len;
	SLIM_SS_FORWARD(ss.s, ss.len, len);

	return SLIM_E_OK;
}

slim_int
slim_svg_read_number(slim_char* in_s, slim_int in_len, slim_fxp* out_fxp, slim_int *out_of)
{
	/* smallest value : 1/256 = 0.00390625 */
	slim_int ret, scale;
	TFracHolder fh;

	if (out_of)
		*out_of = 0;

	if (0 == in_len) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	ret = slim_svg_read_frac(in_s, in_len, 3, &fh);
	if (SLIM_E_OK != ret) {
		if (SLIM_SVG_E_OVERFLOW == ret) {
			if (out_of)
				(*out_of)++;
			out_fxp->n = SLIM_INT_MAX / 256 * fh.fSign;
			ret = SLIM_E_OK;
		}
		SLIM_SVG_TRACE();
		return ret;
	}
	
	if ((SLIM_INT_MAX/512) < SLIM_ABS(fh.fIntg)) {
		SLIM_SVG_TRACE();
		if (out_of)
			(*out_of)++;
		out_fxp->n = SLIM_INT_MAX / 256 * fh.fSign;
		return SLIM_E_OK;
	}
	
	switch(fh.fFracLen) {
	case 0:	scale = 1;	     break;
	case 1:	scale = 10;      break;
	case 2:	scale = 100;     break;
	case 3:	scale = 1000;    break;
	case 4:	scale = 10000;   break;
	case 5:	scale = 100000;  break;
	default:
		SLIM_ASSERT(slim_false);
		fh.fIntg = 0;
		fh.fFrac = 0;
		scale = 1;
		break;
	}
		
	out_fxp->n = fh.fSign*(fh.fIntg*SLIM_FXP_PREC + (fh.fFrac*SLIM_FXP_PREC)/scale);
	return SLIM_E_OK;
}

slim_int
slim_svg_read_number_h(slim_char* in_s, slim_int in_len, slim_fxp_h* out_fxp_h, slim_int *out_of)
{
	slim_int ret, scale;
	TFracHolder fh;

	if (out_of)
		*out_of = 0;

	if (0 == in_len) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	ret = slim_svg_read_frac(in_s, in_len, 4, &fh);
	if (SLIM_E_OK != ret) {
		SLIM_SVG_TRACE();
		if (SLIM_SVG_E_OVERFLOW == ret) {
			if (out_of)
				(*out_of)++;
			out_fxp_h->h = SLIM_INT_MAX / 256 * fh.fSign;
			ret = SLIM_E_OK;
		}
		return ret;
	}

	if ((SLIM_SHORT_MAX/2) < SLIM_ABS(fh.fIntg)) {
		SLIM_SVG_TRACE();
		if (out_of)
			(*out_of)++;
		out_fxp_h->h = SLIM_INT_MAX / 256 * fh.fSign;
		return SLIM_E_OK;
	}

	switch(fh.fFracLen) {
	case 0:	scale = 1;	   break;
	case 1:	scale = 10;    break;
	case 2:	scale = 100;   break;
	case 3:	scale = 1000;  break;
	case 4:	scale = 10000; break;
	default:
		SLIM_ASSERT(slim_false);
		fh.fIntg = 0;
		fh.fFrac = 0;
		scale = 1;
		break;
	}
	
	out_fxp_h->h = fh.fSign*(fh.fIntg*SLIM_FXP_H_PREC + (fh.fFrac*SLIM_FXP_H_PREC)/scale);
	return SLIM_E_OK;
}



/*
 * note that this implementation allow empty list.
 * specification says it is not allowed.
 */
slim_int
slim_svg_read_number_list(slim_char* in_s, slim_int in_len, TLinearArray* out_list, slim_int *out_of)
{
	slim_int  ok;
	slim_bool err;
	slim_bool split;
	slim_split_ss ss[2];
	slim_int overflow;

	SLIM_ASSERT(TLinearArray_ItemSize(out_list) == sizeof(slim_fxp));

	if (out_of)
		*out_of = 0;

	ss[0].s   = in_s;
	ss[0].len = in_len;
	split = slim_true;

	do {
		slim_fxp  fxp;

		split = slim_spltoken_delim(ss, SLIM_SVG_T_COMMAWSP);
		if (!split) {
			break;
		}

		if (0 == ss[1].len) {
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}

		err = slim_svg_read_number(ss[1].s, ss[1].len, &fxp, &overflow);
		if (out_of)
			(*out_of) += overflow;
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return err;
		}

		ok = TLinearArray_Append(out_list, &fxp);
		if(!ok) {
			SLIM_SVG_TRACE();
			return SLIM_E_NOMEM;
		}

	} while (split);

	return SLIM_E_OK;
}

slim_int
slim_svg_read_quantity(slim_char* in_s, slim_int in_len, TFXPQuantity* out_q, slim_int *out_of)
{
	slim_int ret;
	slim_char* s;
	slim_int   len, ulen;
	slim_fxp num;
	slim_int unit;
	TSVGKeywordInfo* info;

	if (in_len <= 0) { return SLIM_E_INVAL; }

	s    = in_s;
	len  = in_len;

	/* read unit first */

	if (SLIM_C('%') == s[len-1]) {
		ulen =  1;
		unit = SLIM_FXP_Q_UNIT_PERCENT;
		goto finish_unit;
	}

	ulen = 0;
	while (ulen < len && slim_isalpha(s[len-ulen -1])) {
		ulen++;
	}
		
	if (0 == ulen) {
		unit = SLIM_FXP_Q_UNIT_NONE;
		goto finish_unit;
	}
		
	info = SVGKeywordInfo_CaseFindSS(s+(len-ulen), ulen);
	if (!info) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	switch (info->fBase.fID) {
	case SLIM_TKID_SVGKW_px:
		unit = SLIM_FXP_Q_UNIT_PX;
		break;
	case SLIM_TKID_SVGKW_pt:
		unit = SLIM_FXP_Q_UNIT_PT;
		break;
	case SLIM_TKID_SVGKW_pc:
		unit = SLIM_FXP_Q_UNIT_PC;
		break;
	case SLIM_TKID_SVGKW_mm:
		unit = SLIM_FXP_Q_UNIT_MM;
		break;
	case SLIM_TKID_SVGKW_cm:
		unit = SLIM_FXP_Q_UNIT_CM;
		break;
	case SLIM_TKID_SVGKW_in:
		unit = SLIM_FXP_Q_UNIT_IN;
		break;
	case SLIM_TKID_SVGKW_em:
		unit = SLIM_FXP_Q_UNIT_EM;
		break;
	case SLIM_TKID_SVGKW_ex:
		unit = SLIM_FXP_Q_UNIT_EX;
		break;
	case SLIM_TKID_SVGKW_deg:
		unit = SLIM_FXP_Q_UNIT_DEG;
		break;
	case SLIM_TKID_SVGKW_grad:
		unit = SLIM_FXP_Q_UNIT_GRAD;
		break;
	case SLIM_TKID_SVGKW_rad:
		unit = SLIM_FXP_Q_UNIT_RAD;
		break;
	case SLIM_TKID_SVGKW_Hz:
		unit = SLIM_FXP_Q_UNIT_HZ;
		break;
	case SLIM_TKID_SVGKW_kHz:
		unit = SLIM_FXP_Q_UNIT_KHZ;
		break;
	case SLIM_TKID_SVGKW_ms:
		unit = SLIM_FXP_Q_UNIT_MSEC;
		break;
	case SLIM_TKID_SVGKW_s:
		unit = SLIM_FXP_Q_UNIT_SEC;
		break;
	default:
		return SLIM_E_INVAL;
	}

 finish_unit:

	ret = slim_svg_read_number(s, len-ulen, &num, out_of);
	if (SLIM_E_OK != ret) {
		SLIM_SVG_TRACE();
		return ret;
	}
	
	out_q->fNum  = num;
	out_q->fUnit = unit;

	return SLIM_E_OK;
}


slim_int
slim_svg_read_time(slim_char* in_s, slim_int in_len, slim_int *out_sstime)
{
	slim_int err;
	TFXPQuantity time;
	slim_fxp milli;
	slim_fxp fxp_time;
	slim_int overflow;

	SLIM_STRUCT_UNINITIALIZE(fxp_time);

	overflow = 0;
	err = slim_svg_read_quantity(in_s, in_len, &time, &overflow);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}
	if (overflow > 0) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_OVERFLOW;
	}
	switch (TFXPQuantity_Unit(&time)) {
	case SLIM_FXP_Q_UNIT_SEC:
	case SLIM_FXP_Q_UNIT_NONE:
		SLIM_FXP_SET(fxp_time, TFXPQuantity_Num(&time));
		SLIM_FXP_SET_INT(milli, 1000);
		SLIM_FXP_MUL(fxp_time, fxp_time, milli); 
		break;
	case SLIM_FXP_Q_UNIT_MSEC:
		SLIM_FXP_SET(fxp_time, TFXPQuantity_Num(&time));
		break;
	default:
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	*out_sstime = SLIM_FXP_INT(fxp_time); 

	return SLIM_E_OK;
}

static slim_int
slim_svg_is_path_command(slim_char in_ch)
{
	/*
	 * performance enhancement opportunity
	 * - use ctype style 
	 */
	switch(in_ch) {
	case SLIM_C('M'):
	case SLIM_C('m'):
	case SLIM_C('Z'):
	case SLIM_C('z'):
	case SLIM_C('L'):
	case SLIM_C('l'):
	case SLIM_C('H'):
	case SLIM_C('h'):
	case SLIM_C('V'):
	case SLIM_C('v'):
	case SLIM_C('C'):
	case SLIM_C('c'):
	case SLIM_C('S'):
	case SLIM_C('s'):
	case SLIM_C('Q'):
	case SLIM_C('q'):
	case SLIM_C('T'):
	case SLIM_C('t'):
	case SLIM_C('A'):
	case SLIM_C('a'):
		return slim_true;
	default:
		return slim_false;
	}

}

void
slim_svg_to_path_command(slim_char in_ch, slim_half* out_type, slim_half* out_flag)
{
	SLIM_ASSERT(slim_svg_is_path_command(in_ch));

	*out_flag = 0;
	if (slim_islower(in_ch)) {
		*out_flag |= SLIM_FXP_CODE_FLAG_RELATIVE;
	}

	switch (slim_toupper(in_ch)) {
	case SLIM_C('M'):
		*out_type = SLIM_FXP_CODE_PATH_M;
		break;
	case SLIM_C('Z'):
		*out_type = SLIM_FXP_CODE_PATH_Z;
		break;
	case SLIM_C('L'):
		*out_type = SLIM_FXP_CODE_PATH_L;
		break;
	case SLIM_C('H'):
		*out_type = SLIM_FXP_CODE_PATH_H;
		break;
	case SLIM_C('V'):
		*out_type = SLIM_FXP_CODE_PATH_V;
		break;
	case SLIM_C('C'):
		*out_type = SLIM_FXP_CODE_PATH_C;
		break;
	case SLIM_C('S'):
		*out_type = SLIM_FXP_CODE_PATH_S;
		break;
	case SLIM_C('Q'):
		*out_type = SLIM_FXP_CODE_PATH_Q;
		break;
	case SLIM_C('T'):
		*out_type = SLIM_FXP_CODE_PATH_T;
		break;
	case SLIM_C('A'):
		*out_type = SLIM_FXP_CODE_PATH_A;
		break;
	default:
		SLIM_ASSERT(slim_false);
		*out_type = SLIM_FXP_CODES; /* just for safe */
		break;
	}

}

#define SLIM_SVG_T_PATH_PARAMDELIM SLIM_T("e-, \r\n\t")

slim_int
slim_svg_read_path_param(slim_char* in_s, slim_int in_len, TFXPCodeBuilder* inout_builder, slim_int *out_of)
{
	slim_split_ss ss[2];
	slim_int overflow;

	if (out_of)
		*out_of = 0;

	ss[0].s   = in_s;
	ss[0].len = in_len;
	slim_ss_zapwhite(&(ss[0].s), &(ss[0].len));
	while (0 < ss[0].len && 
		   slim_spltoken_delim(ss, SLIM_SVG_T_PATH_PARAMDELIM)) {
		slim_int err;
		slim_fxp num;

		err = slim_svg_read_number(ss[1].s, ss[1].len, &num, &overflow);
		if (err < 0) {
			SLIM_SVG_TRACE();
			TFXPCodeBuilder_SetError(inout_builder);
			return err; 
		}

		if (out_of)
			(*out_of) += overflow;

		if (0 < ss[0].len && in_s < ss[0].s && 
			(SLIM_C('e') == ss[0].s[0] || SLIM_C('E') == ss[0].s[0])) {
			slim_bool ok;
			slim_split_ss pre_e; 

			pre_e = ss[1];

			ok = slim_spltoken_delim(ss, SLIM_SVG_T_PATH_PARAMDELIM);
			if (!ok) {
				SLIM_SVG_TRACE();
				return SLIM_E_INVAL;
			}

			ss[1].len = (ss[1].s - pre_e.s) + ss[1].len;
			ss[1].s   = pre_e.s;

			err = slim_svg_read_number(ss[1].s, ss[1].len, &num, &overflow);
			if (out_of)
				(*out_of) += overflow;
			if (err < 0) {
				SLIM_SVG_TRACE();
				TFXPCodeBuilder_SetError(inout_builder);
				return err; 
			}

		}

		if (in_s < ss[1].s && SLIM_C('-') == ss[1].s[-1]) {
			SLIM_FXP_NEG(num, num);
		}

		err = TFXPCodeBuilder_AppendParam(inout_builder, num);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			TFXPCodeBuilder_SetError(inout_builder);
			return err;
		}
	}

	SLIM_ASSERT(in_s <= ss[0].s);
	return SLIM_E_OK;
}

slim_int
slim_svg_read_path(slim_char* in_s, slim_int in_len, TFXPCodeBuilder* inout_builder, slim_int *out_of)
{
	slim_int  len;
	slim_char *s, *end;
	slim_int  nitem;
	slim_int overflow;

	if (out_of)
		*out_of = 0;

	s     = in_s;
	len   = in_len;
	nitem = 0;

	slim_ss_zapwhite(&s, &len);

	if (0 == len) {
		return SLIM_E_OK;
	}

	if (!slim_svg_is_path_command(s[0])) {
		SLIM_SVG_TRACE();
		TFXPCodeBuilder_SetError(inout_builder);
		return SLIM_E_INVAL;
	}

	end = s + len;
	while(s < end) {
		slim_half type;
		slim_half flag;
		slim_char ch;
		slim_int  err;
		slim_int  param_len;

		/* 
		 * parse a command
		 */
		ch = s[0];

		if (!slim_svg_is_path_command(ch)) {
			SLIM_SVG_TRACE();
			TFXPCodeBuilder_SetError(inout_builder);
			return SLIM_E_INVAL;
		}

		if (!TFXPCodeBuilder_IsCurrentItemValid(inout_builder)) {
			SLIM_SVG_TRACE();
			TFXPCodeBuilder_SetError(inout_builder);
			return SLIM_E_INVAL;
		}

		slim_svg_to_path_command(ch, &type, &flag);
		err = TFXPCodeBuilder_AppendItem(inout_builder, type, flag);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			TFXPCodeBuilder_SetError(inout_builder);
			return err;
		}

		nitem++;
		s++;

		/*
		 * parse parameters
		 */
		param_len = 0;
		while ((s + param_len < end) && !slim_svg_is_path_command(s[param_len])) {
			param_len++;
		}
		
		err = slim_svg_read_path_param(s, param_len, inout_builder, &overflow);
		if (out_of)
			(*out_of) += overflow;
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			TFXPCodeBuilder_SetError(inout_builder);
			return err;
		}

		s += param_len;
	}

	if (!TFXPCodeBuilder_IsCurrentItemValid(inout_builder)) {
		SLIM_SVG_TRACE();
		TFXPCodeBuilder_SetError(inout_builder);
		return SLIM_E_INVAL;
	}

	if (0 == nitem) {
		SLIM_SVG_TRACE();
		TFXPCodeBuilder_SetError(inout_builder);
		return SLIM_E_INVAL; /* empty path is not allowed */
	}

	return SLIM_E_OK;
}

slim_int
slim_svg_read_fxprect(slim_char* in_s, slim_int in_len, TFXPRect* out_rect, slim_int *out_of)
{
	slim_int err;
	slim_bool split;
	slim_split_ss ss[2];
	slim_int i;
	slim_fxp vals[4];
	slim_int overflow;

	SLIM_INT_UNINITIALIZE(err);

	if (out_of)
		*out_of = 0;

	ss[0].s   = in_s;
	ss[0].len = in_len;
	split = slim_true;

	for (i = 0; i <= 3; i++) {
		split = slim_spltoken_delim(ss, SLIM_SVG_T_COMMAWSP);
		if (!split) {
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}
		err = slim_svg_read_number(ss[1].s, ss[1].len, &vals[i], &overflow);
		if (out_of)
			(*out_of) += overflow;
		if (SLIM_E_OK != err) {
			break;
		}
	}

	out_rect->fX = vals[0];
	out_rect->fY = vals[1];
	out_rect->fWidth = vals[2];
	out_rect->fHeight = vals[3];

	/* TODO: care invalid value */

	return err;
}

slim_int
slim_svg_code_command_type(slim_int in_id, slim_short* out_type)
{
	/* TODO: other path commands? */
	switch(in_id) {
	case SLIM_TKID_SVGKW_translate:
		*out_type = SLIM_FXP_CODE_TRFM_TRANSLATE;
		break;
	case SLIM_TKID_SVGKW_scale:
		*out_type = SLIM_FXP_CODE_TRFM_SCALE;
		break;
	case SLIM_TKID_SVGKW_rotate:
		*out_type = SLIM_FXP_CODE_TRFM_ROTATE;
		break;
	case SLIM_TKID_SVGKW_skewX:
		*out_type = SLIM_FXP_CODE_TRFM_SKEWX;
		break;
	case SLIM_TKID_SVGKW_skewY:
		*out_type = SLIM_FXP_CODE_TRFM_SKEWY;
		break;
	case SLIM_TKID_SVGKW_matrix:
		*out_type = SLIM_FXP_CODE_TRFM_MATRIX;
		break;
	default:
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	return SLIM_E_OK;
}

slim_int
slim_svg_read_transform(slim_char* in_s, slim_int in_len, TFXPCodeBuilder* inout_builder, slim_int *out_of)
{
	slim_int  nitem;
	slim_int  err;
	slim_bool ok;
	slim_split_ss whole[2];
	slim_int overflow;

	if (out_of)
		*out_of = 0;

	SLIM_SPLIT_SS_SET(whole[0], in_s, in_len);

	nitem = 0;
	err  = SLIM_E_INVAL;
	while(slim_splboth_char(whole, SLIM_SVG_C_KET)) {

		TSVGKeywordInfo* info;
		slim_split_ss exp[2], kwd[2];
		slim_short type;

		exp[0] = whole[1];
		ok = slim_splboth_char(exp, SLIM_SVG_C_BRA);
		if (!ok) {
			SLIM_SVG_TRACE();
			TFXPCodeBuilder_SetError(inout_builder);
			return SLIM_E_INVAL;
		}

		kwd[0] = exp[1];
		ok = slim_spltoken_span_ctype(kwd, SLIM_CLIB_CTYPE_ALPHA);
		if (!ok) {
			SLIM_SVG_TRACE();
			TFXPCodeBuilder_SetError(inout_builder);
			return err;
		}

		info = SVGKeywordInfo_CaseFindSS(kwd[1].s, kwd[1].len);
		if (!info) {
			SLIM_SVG_TRACE();
			TFXPCodeBuilder_SetError(inout_builder);
			return SLIM_E_INVAL;
		}

		err = slim_svg_code_command_type(info->fBase.fID, &type);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			TFXPCodeBuilder_SetError(inout_builder);
			return err;
		}

		if (!TFXPCodeBuilder_IsCurrentItemValid(inout_builder)) {
			SLIM_SVG_TRACE();
			TFXPCodeBuilder_SetError(inout_builder);
			return SLIM_E_INVAL;
		}
		
		err = TFXPCodeBuilder_AppendItem(inout_builder, type, 0);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			TFXPCodeBuilder_SetError(inout_builder);
			return err;
		}

		nitem++;

		while (slim_spltoken_delim(exp, SLIM_SVG_T_COMMAWSP)) {
			slim_fxp num;

			slim_ss_zapwhite(&(exp[1].s), &(exp[1].len));
			err = slim_svg_read_number(exp[1].s, exp[1].len, &num, &overflow);
			if (out_of)
				(*out_of) += overflow;
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				TFXPCodeBuilder_SetError(inout_builder);
				return err;
			}
			
			err = TFXPCodeBuilder_AppendParam(inout_builder, num);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				TFXPCodeBuilder_SetError(inout_builder);
				return err;
			}

		}
			
	}

	if (!TFXPCodeBuilder_IsCurrentItemValid(inout_builder)) {
		TFXPCodeBuilder_SetError(inout_builder);
		return SLIM_E_INVAL;
	}

    if (0 == nitem) {
		SLIM_SVG_TRACE();
		TFXPCodeBuilder_SetError(inout_builder);
		return SLIM_E_INVAL;
	}

	return SLIM_E_OK;
}

slim_int
slim_svg_read_transform_tm(slim_char* in_s, slim_int in_len, TFXPTransform* out_tm, slim_int *out_of)
{
	slim_bool ok;
	slim_int  err;
	TFXPCodeClass ccls;
	TFXPCode code;
	TFXPCodeBuilder cbuilder;

	ok  = FXPCode_Initialize(&ccls);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	TFXPCodeBuilder_Initialize(&cbuilder, &ccls, &code);
	err = slim_svg_read_transform(in_s, in_len, &cbuilder, out_of);
	TFXPCodeBuilder_Finalize(&cbuilder);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto finish;
	}

	err = TransformBuilder_Build(&ccls, &code, out_tm);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);

 finish:
	FXPCode_Finalize(&ccls);

	return err;
}



slim_int
slim_svg_read_point(slim_char* in_s, slim_int in_len, slim_fxp* out_x, slim_fxp* out_y, slim_int *out_of)
{
	slim_bool err;
	slim_bool split;
	slim_split_ss ss[2];
	slim_fxp fxp[2];
	slim_int i;
	slim_int overflow;

	if (out_of)
		*out_of = 0;

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	split = slim_splboth_delim(ss, SLIM_SVG_T_COMMAWSP);
	if (!split) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	for (i = 0; i <= 1; i++) {
		TFXPQuantity q;
		if (0 == ss[i].len) {
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}
		slim_ss_zapwhite(&ss[i].s, &ss[i].len);
		err = slim_svg_read_quantity(ss[i].s, ss[i].len, &q, &overflow);
		if (out_of)
			(*out_of) += overflow;
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return err;
		}

		if (TFXPQuantity_IsPercent(&q)) {
			/* TODO: handle percent */
			fxp[i] = q.fNum;
		} else {
			TFXPQuantity_Resolve(&q, &fxp[i]);
		}
	}

	*out_x = fxp[1];
	*out_y = fxp[0];
	return SLIM_E_OK;
}

slim_int
slim_svg_read_points(slim_char* in_s, slim_int in_len, TFXPCodeBuilder* inout_builder, slim_int *out_of)
{
	slim_int  err;
	slim_bool ok;
	slim_bool split;
	slim_split_ss ss[2];
	slim_int overflow;

	if (out_of)
		*out_of = 0;

	ss[0].s   = in_s;
	ss[0].len = in_len;
	split = slim_true;

	do {
		slim_fxp  fxp;
		TFXPQuantity q;

		split = slim_spltoken_delim(ss, SLIM_SVG_T_COMMAWSP);
		if (!split) {
			break;
		}

		if (0 == ss[1].len) {
			SLIM_SVG_TRACE();
			TFXPCodeBuilder_SetError(inout_builder);
			return SLIM_E_INVAL;
		}

		err = slim_svg_read_quantity(ss[1].s, ss[1].len, &q, &overflow);
		if (out_of)
			(*out_of) += overflow;
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			TFXPCodeBuilder_SetError(inout_builder);
			return err;
		}

		if (TFXPQuantity_IsPercent(&q)) {
			/* TODO: handle percent */
			fxp = q.fNum;
		} else {
			TFXPQuantity_Resolve(&q, &fxp);
		}

		err = TFXPCodeBuilder_AppendParam(inout_builder, fxp);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			TFXPCodeBuilder_SetError(inout_builder);
			return err;
		}

	} while (split);

	
	ok = TFXPCodeBuilder_IsCurrentItemValid(inout_builder);
	if (!ok) {
		SLIM_SVG_TRACE();
		TFXPCodeBuilder_SetError(inout_builder);
		return SLIM_E_INVAL;
	}

	return SLIM_E_OK;
}


slim_int
slim_svg_read_view_box(slim_char* in_s, slim_int in_len, TFXPRect *out_viewbox, slim_int *out_of)
{
	slim_split_ss ss[2];
	slim_char *delimiters = SLIM_SVG_T_COMMAWSP;
	slim_int overflow;
	slim_int err;

	if (out_of)
		*out_of = 0;

	ss[0].s   = in_s;
	ss[0].len = in_len;

	if (!slim_spltoken_delim(ss, delimiters))
		return SLIM_E_INVAL;

	err = slim_svg_read_number(ss[1].s, ss[1].len, &out_viewbox->fX, &overflow);
	if (out_of)
		(*out_of) += overflow;
	if (SLIM_E_OK != err)
		return err;
	if (!slim_spltoken_delim(ss, delimiters))
		return SLIM_E_INVAL;

	err = slim_svg_read_number(ss[1].s, ss[1].len, &out_viewbox->fY, &overflow);
	if (out_of)
		(*out_of) += overflow;
	if (SLIM_E_OK != err)
		return err;
	if (!slim_spltoken_delim(ss, delimiters))
		return SLIM_E_INVAL;

	err = slim_svg_read_number(ss[1].s, ss[1].len, &out_viewbox->fWidth, &overflow);
	if (out_of)
		(*out_of) += overflow;
	if (SLIM_E_OK != err)
		return err;
	if (!slim_spltoken_delim(ss, delimiters))
		return SLIM_E_INVAL;

	err = slim_svg_read_number(ss[1].s, ss[1].len, &out_viewbox->fHeight, &overflow);
	if (out_of)
		(*out_of) += overflow;
	if (SLIM_E_OK != err)
		return err;

	return SLIM_E_OK;
}

slim_int
slim_svg_read_preserve_aspect_ratio(slim_char *in_s, slim_int in_len, TPreserveAspectRatio *out_par)
{
	slim_split_ss ss[2];
	TSVGKeywordInfo *token;
	TPreserveAspectRatio par;
#define SLIM_T_LEN(text_literal) (sizeof(text_literal)-1)

	TPreserveAspectRatio_Clear(&par);

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);

	if (!slim_spltoken_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE))
		return SLIM_E_INVAL;
	
	par.fFlag = 0;

	/* defer */
	if (!slim_ss_strcmp_ss(ss[1].s, ss[1].len, SLIM_T("defer"), SLIM_T_LEN("defer"))) {
		par.fFlag |= SLIM_SVG_PAR_DEFER;
		if (!slim_spltoken_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE))
			return SLIM_E_INVAL;
	}

	/* align */
	token = SVGKeywordInfo_CaseFindSS(ss[1].s, ss[1].len);
	if (!token)
		return SLIM_E_INVAL;
	switch (token->fBase.fID) {
	case SLIM_TKID_SVGKW_none:
		par.fAlign = SLIM_SVG_PAR_ALIGN_none;
		break;
	case SLIM_TKID_SVGKW_xMinYMin:
		par.fAlign = SLIM_SVG_PAR_ALIGN_xMinYMin;
		break;
	case SLIM_TKID_SVGKW_xMidYMin:
		par.fAlign = SLIM_SVG_PAR_ALIGN_xMidYMin;
		break;
	case SLIM_TKID_SVGKW_xMaxYMin:
		par.fAlign = SLIM_SVG_PAR_ALIGN_xMaxYMin;
		break;
	case SLIM_TKID_SVGKW_xMinYMid:
		par.fAlign = SLIM_SVG_PAR_ALIGN_xMinYMid;
		break;
	case SLIM_TKID_SVGKW_xMidYMid:
		par.fAlign = SLIM_SVG_PAR_ALIGN_xMidYMid;
		break;
	case SLIM_TKID_SVGKW_xMaxYMid:
		par.fAlign = SLIM_SVG_PAR_ALIGN_xMaxYMid;
		break;
	case SLIM_TKID_SVGKW_xMinYMax:
		par.fAlign = SLIM_SVG_PAR_ALIGN_xMinYMax;
		break;
	case SLIM_TKID_SVGKW_xMidYMax:
		par.fAlign = SLIM_SVG_PAR_ALIGN_xMidYMax;
		break;
	case SLIM_TKID_SVGKW_xMaxYMax:
		par.fAlign = SLIM_SVG_PAR_ALIGN_xMaxYMax;
		break;
	default:
		return SLIM_E_INVAL;
	}

	if (!slim_spltoken_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE))
		goto finish;
		
	/* meetOrSlice */
	if (!slim_ss_strcmp_ss(ss[1].s, ss[1].len, SLIM_T("slice"), SLIM_T_LEN("slice")))
		par.fFlag |= SLIM_SVG_PAR_SLICE;

 finish:
	*out_par = par;
	return SLIM_E_OK;
}


static slim_int
slim_svg_paint_type_by_token(TToken* in_token, slim_bool* out_current_color, slim_bool* out_inherit, slim_bool* out_color, slim_bool* out_url)
{
	switch (in_token->fID) {
	case SLIM_TKID_SVGKW_none:
		*out_current_color = *out_inherit = *out_color = *out_url = slim_false;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_currentColor:
		*out_inherit = *out_color = *out_url = slim_false;
		*out_current_color = slim_true;
		return SLIM_E_OK;
	case SLIM_TKID_SVGKW_inherit:
		*out_current_color = *out_color = *out_url = slim_false;
		*out_inherit = slim_true;
		return SLIM_E_OK;
	default:
		return SLIM_E_INVAL;
	}
}

static slim_int
slim_svg_read_color_token(slim_char* in_s, slim_int in_len, TColor* out_color)
{
	THTMLColorInfo* info;

	info = HTMLColorInfo_FindSS(in_s, in_len);
	if (!info) {
		return SLIM_E_INVAL;
	}

	*out_color = info->fColor;
	return SLIM_E_OK;
}

#define SLIM_SVG_COLOR_FROM_HEX(hi, lo) (((hi)<<4)+(lo))
#define SLIM_SVG_IS_VALID_RGB(r, g, b) \
        (0 <= (r) && (r) < 256 &&      \
         0 <= (g) && (g) < 256 &&      \
         0 <= (b) && (b) < 256)

static slim_int
slim_svg_read_color_hex(slim_char* in_s, slim_int in_len, TColor* out_color)
{
	slim_char* s;
	slim_int   len;

	slim_int r, g, b;

	s   = in_s;
	len = in_len;

	if (SLIM_C('#') != s[0]) {
		return SLIM_E_INVAL;
	}

	SLIM_SS_INC(s, len);

	switch (len) {
	case 3:
		r = slim_ctoi(s[0]);
		g = slim_ctoi(s[1]);
		b = slim_ctoi(s[2]);
		if (!SLIM_SVG_IS_VALID_RGB(r, g, b)) {
			return SLIM_E_INVAL; 
		} else {
			*out_color = SLIM_COLOR_RGB((r<<4)|(r), (g<<4)|(g), (b<<4)|(b));
			return SLIM_E_OK;
		}
	case 6:
		r = SLIM_SVG_COLOR_FROM_HEX(slim_ctoi(s[0]), slim_ctoi(s[1]));
		g = SLIM_SVG_COLOR_FROM_HEX(slim_ctoi(s[2]), slim_ctoi(s[3]));
		b = SLIM_SVG_COLOR_FROM_HEX(slim_ctoi(s[4]), slim_ctoi(s[5]));
		if (!SLIM_SVG_IS_VALID_RGB(r,g,b)) {
			return SLIM_E_INVAL; 
		} else {
			*out_color = SLIM_COLOR_RGB(r, g, b);
			return SLIM_E_OK;
		}
	default:
		return SLIM_E_INVAL;
	}/*switch*/
}

static slim_int
slim_svg_read_color_dec(slim_char* in_s, slim_int in_len, TColor* out_color, slim_int *out_of)
{
	slim_bool ok;
	slim_split_ss scope[2];
	slim_int i;
	slim_int rgb[3];

	if (in_len < 5 ||
		(!slim_ss_prefix_cs(in_s, in_len, SLIM_T("rgb")))) {
		return SLIM_E_INVAL;
	}/*if*/

	SLIM_SPLIT_SS_SET(scope[0], in_s, in_len);
	/* skip "(" */
	ok = slim_splboth_char(scope, SLIM_SVG_C_BRA);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	/* skip to ")" */
	ok = slim_splboth_char(scope, SLIM_SVG_C_KET);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	scope[0] = scope[1];
	slim_ss_zapwhite(&(scope[0].s), &(scope[0].len));

	for (i=0; i<3; ++i) {
		slim_bool percent;
		slim_fxp  val;
		slim_int  err;

		if (!slim_spltoken_delim(scope, SLIM_SVG_T_COMMAWSP)) {
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}

		if (scope[1].len < 1) {
			return SLIM_E_INVAL;
		}

		if (SLIM_C('%') == scope[1].s[scope[1].len-1]) {
			percent = slim_true;
			scope[1].len--;
		} else {
			percent = slim_false;
		}

		err = slim_svg_read_number(scope[1].s, scope[1].len, &val, out_of);
		if (SLIM_E_OK != err) {
			return err;
		}
		
		if (percent) {
			rgb[i] = (SLIM_FXP_INT(val)*255)/100;
		} else {
			rgb[i] = SLIM_FXP_INT(val);
		}

	}/*for*/

	rgb[0] = SLIM_CLAMP(rgb[0], 0, 255);
	rgb[1] = SLIM_CLAMP(rgb[1], 0, 255);
	rgb[2] = SLIM_CLAMP(rgb[2], 0, 255);
	*out_color = SLIM_COLOR_RGB(rgb[0], rgb[1], rgb[2]);

	return SLIM_E_OK;
}

slim_int
slim_svg_read_color(slim_char* in_s, slim_int in_len, TColor* out_color, slim_int *out_of)
{
	slim_int err;

	if (out_of)
		*out_of = 0;

	err = slim_svg_read_color_token(in_s, in_len, out_color);
	if (SLIM_E_OK == err) {
		return SLIM_E_OK;
	}

	err = slim_svg_read_color_hex(in_s, in_len, out_color);
	if (SLIM_E_OK == err) {
		return SLIM_E_OK;
	}

	err = slim_svg_read_color_dec(in_s, in_len, out_color, out_of);
	if (SLIM_E_OK == err) {
		return SLIM_E_OK;
	}

	return SLIM_E_INVAL;
}



static slim_int
slim_svg_read_url(slim_char *in_s, slim_int in_len, slim_char** out_url_s, slim_int* out_url_len)
{
	slim_bool ok;
	slim_split_ss scope[2];

	if (in_len < 5 ||
		(!slim_ss_prefix_cs(in_s, in_len, SLIM_T("url")))) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}/*if*/

	scope[0].s   = in_s;
	scope[0].len = in_len;

	/* skip "(" */
	ok = slim_splboth_char(scope, SLIM_SVG_C_BRA);
	if (!ok) { 
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	/* skip to ")" */
	ok = slim_splboth_char(scope, SLIM_SVG_C_KET);
	if (!ok) { 
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	slim_ss_zapwhite(&(scope[1].s), &(scope[1].len));

	*out_url_s   = scope[1].s;
	*out_url_len = scope[1].len;

	return SLIM_E_OK;
}

static slim_int slim_svg_read_paint_x(slim_char *in_s, slim_int in_len, slim_bool* out_current_color, slim_bool* out_inherit, slim_bool* out_color, slim_bool* out_url, slim_char** out_url_s, slim_int* out_url_len, TColor* out_val);
static slim_int slim_svg_read_paint_w_url(slim_char *in_s, slim_int in_len, slim_bool* out_current_color, slim_bool* out_inherit, slim_bool* out_color, slim_bool* out_url, slim_char** out_url_s, slim_int* out_url_len, TColor* out_val);

static slim_int
slim_svg_read_paint_x(slim_char *in_s, slim_int in_len, slim_bool* out_current_color, slim_bool* out_inherit, slim_bool* out_color, slim_bool* out_url, slim_char** out_url_s, slim_int* out_url_len, TColor* out_val)
{
	slim_bool err;
	TToken* token;

	/* "inherit", "currentColor", "none" */
	token = (TToken*)SVGKeywordInfo_CaseFindSS(in_s, in_len);
	if (token) {
		return slim_svg_paint_type_by_token(token, out_current_color, out_inherit, out_color, out_url);
	}

	/* #xxx, #xxxxxx, rgb(xx,xx,xx), white, black, ... */
	err = slim_svg_read_color(in_s, in_len, out_val, 0);
	if (SLIM_E_OK == err) {
		*out_color = slim_true;
		*out_inherit = *out_current_color = *out_url = slim_false;
		return SLIM_E_OK;
	}

	if (out_url_s) {
		err = slim_svg_read_paint_w_url(in_s, in_len, out_current_color, out_inherit, out_color, out_url, out_url_s, out_url_len, out_val);
		if (SLIM_E_OK == err) {
			SLIM_ASSERT(*out_url);
			return SLIM_E_OK;
		}
	}

	return SLIM_E_INVAL;
}

static slim_int
slim_svg_read_paint_w_url(slim_char *in_s, slim_int in_len, slim_bool* out_current_color, slim_bool* out_inherit, slim_bool* out_color, slim_bool* out_url, slim_char** out_url_s, slim_int* out_url_len, TColor* out_val)
{
	slim_bool ok;
	slim_int  err;
	slim_split_ss scope[2];

	slim_bool  nouse_b;

	scope[0].s   = in_s;
	scope[0].len = in_len;

	/* skip to ")" */
	ok = slim_splafter_char(scope, SLIM_SVG_C_KET);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	err = slim_svg_read_url(scope[1].s, scope[1].len, out_url_s, out_url_len);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	if (scope[0].s <= in_s) {
		/* guarantee progress to stop inf. recursion */
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL; 
	}

	slim_ss_zapwhite(&scope[0].s, &scope[0].len);
	err = slim_svg_read_paint_x(scope[0].s, scope[0].len, out_current_color, out_inherit, out_color, &nouse_b, slim_nil, 0, out_val);
	if (SLIM_E_OK == err) {
		*out_url = slim_true;
	} else {
		*out_url = slim_true;
		*out_inherit = *out_current_color = *out_color = slim_false;
	}

	return SLIM_E_OK;
}

slim_int
slim_svg_read_paint(slim_char *in_s, slim_int in_len, slim_bool* out_current_color, slim_bool* out_inherit, slim_bool* out_color, slim_bool* out_url, slim_char** out_url_s, slim_int* out_url_len, TColor* out_val)
{
	slim_int err;
	err = slim_svg_read_paint_x(in_s, in_len, out_current_color, out_inherit, out_color, out_url, out_url_s, out_url_len, out_val);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	return err;
}


slim_int
slim_svg_read_transform_code(slim_char* in_s, slim_int in_len, slim_half in_command, TFXPCodeBuilder* inout_builder, slim_int *out_of)
{
	slim_int err;

	if (!TFXPCodeBuilder_IsCurrentItemValid(inout_builder)) {
		SLIM_SVG_TRACE();
		TFXPCodeBuilder_SetError(inout_builder);
		return SLIM_E_INVAL;
	}

	err = TFXPCodeBuilder_AppendItem(inout_builder, in_command, SLIM_FLAG_NONE);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		TFXPCodeBuilder_SetError(inout_builder);
		return err;
	}

	err = slim_svg_read_path_param(in_s, in_len, inout_builder, out_of);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		TFXPCodeBuilder_SetError(inout_builder);
		return err;
	}

	return SLIM_E_OK;
}

slim_int
slim_svg_read_inline_style(slim_char* in_s, slim_int in_len, slim_svg_handle_style_proc in_proc, void* in_arg)
{
	slim_int err;
	slim_split_ss ss[3];

	err = SLIM_E_OK;
	ss[0].s   = in_s;
	ss[0].len = in_len;

	do {
		slim_splboth_char(ss, SLIM_C(';'));
		slim_splboth_char(&ss[1], SLIM_C(':'));
		slim_ss_zapwhite(&ss[1].s, &ss[1].len); /* value */
		slim_ss_zapwhite(&ss[2].s, &ss[2].len); /* name  */

		err = in_proc(ss[2].s, ss[2].len, ss[1].s, ss[1].len, in_arg);
		if (SLIM_E_NOTFOUND == err)
			err = SLIM_E_OK;
	} while (ss[0].len > 0 && (SLIM_E_OK == err));

	return err;
}

#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /* SLIM_CONFIG_USE_SVG */
