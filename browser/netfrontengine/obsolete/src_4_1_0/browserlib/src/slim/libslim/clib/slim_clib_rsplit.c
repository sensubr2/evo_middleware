/*
	slim_clib_rsplit.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/* function */

static void
slim_rsplxxx_split(slim_split_ss *inout_ss, slim_char *in_s, slim_int in_slen, slim_bool in_found, slim_int in_found_len, slim_int in_xxx)
{
	slim_char *t;
	slim_int tlen;

	in_slen = inout_ss[0].len - in_slen;
	t = inout_ss[0].s;
	switch (in_xxx){
	case SLIM_CLIB_SPLIT_BOTH:
		tlen = in_s - t;
		if (in_found) SLIM_SS_FORWARD(in_s, in_slen, in_found_len);
		break;
	case SLIM_CLIB_SPLIT_AFTER:
		tlen = in_s - t;
		break;
	case SLIM_CLIB_SPLIT_BEFORE:
		if (in_found) SLIM_SS_FORWARD(in_s, in_slen, in_found_len);
		tlen = in_s - t;
		break;
	default:
		tlen = 0;
		SLIM_ASSERT(slim_false);
	}
	SLIM_SPLIT_SS_SET(inout_ss[0], t, tlen);
	SLIM_SPLIT_SS_SET(inout_ss[1], in_s, in_slen);
}

/* API */

slim_bool
slim_rsplxxx_char(slim_split_ss *inout_ss, slim_int in_c, slim_int in_xxx)
{
	slim_char *s;
	slim_int slen;
	slim_bool found;

	SLIM_ENTER(slim_rsplxxx_char);

	/* find char */
	slen = inout_ss[0].len; s = inout_ss[0].s + slen;
	found = slim_false;
	while (slen > 0){
		s--; slen--;
		if (*s == in_c){
			found = slim_true;
			goto char_found;
		}
	}
char_found:
	slim_rsplxxx_split(inout_ss, s, slen, found, 1, in_xxx);
	return found;
}

slim_bool
slim_rsplxxx_ichar(slim_split_ss *inout_ss, slim_int in_c, slim_int in_xxx)
{
	slim_char *s;
	slim_int slen;
	slim_bool found;

	SLIM_ENTER(slim_rsplxxx_char);

	/* find char */
	slen = inout_ss[0].len; s = inout_ss[0].s + slen;
	found = slim_false;
	while (slen > 0){
		s--; slen--;
		if (slim_tolower(*s) == slim_tolower(in_c)){
			found = slim_true;
			goto char_found;
		}
	}
char_found:
	slim_rsplxxx_split(inout_ss, s, slen, found, 1, in_xxx);
	return found;
}

slim_bool
slim_rsplxxx_delim_ctype(slim_split_ss *inout_ss, slim_int in_ctype, slim_int in_xxx)
{
	slim_char *s;
	slim_int slen;
	slim_bool found;

	SLIM_ENTER(slim_rsplxxx_delim_ctype);

	/* find char */
	slen = inout_ss[0].len; s = inout_ss[0].s + slen;
	found = slim_false;
	while (slen > 0){
		s--; slen--;
		if (slim_isctype(*s, in_ctype)){
			found = slim_true;
			goto char_found;
		}
	}
char_found:
	slim_rsplxxx_split(inout_ss, s, slen, found, 1, in_xxx);
	return found;
}

slim_bool
slim_rsplxxx_delim_ctype_proc(slim_split_ss *inout_ss, slim_ctype_proc in_ctype_proc, slim_int in_xxx)
{
	slim_char *s;
	slim_int slen;
	slim_bool found;

	SLIM_ENTER(slim_rsplxxx_delim_ctype_proc);

	/* find char */
	slen = inout_ss[0].len; s = inout_ss[0].s + slen;
	found = slim_false;
	while (slen > 0){
		s--; slen--;
		if ((*in_ctype_proc)(*s)){
			found = slim_true;
			goto char_found;
		}
	}
char_found:
	slim_rsplxxx_split(inout_ss, s, slen, found, 1, in_xxx);
	return found;
}

slim_bool
slim_rsplxxx_span_ctype(slim_split_ss *inout_ss, slim_int in_ctype, slim_int in_xxx)
{
	slim_char *s;
	slim_int slen;
	slim_bool found;

	SLIM_ENTER(slim_rsplxxx_delim_ctype);

	/* find char */
	slen = inout_ss[0].len; s = inout_ss[0].s + slen;
	found = slim_false;
	while (slen > 0){
		s--; slen--;
		if (!(slim_isctype(*s, in_ctype))){
			found = slim_true;
			goto char_found;
		}
	}
char_found:
	slim_rsplxxx_split(inout_ss, s, slen, found, 1, in_xxx);
	return found;
}

slim_bool
slim_rsplxxx_span_ctype_proc(slim_split_ss *inout_ss, slim_ctype_proc in_ctype_proc, slim_int in_xxx)
{
	slim_char *s;
	slim_int slen;
	slim_bool found;

	SLIM_ENTER(slim_rsplxxx_delim_ctype_proc);

	/* find char */
	slen = inout_ss[0].len; s = inout_ss[0].s + slen;
	found = slim_false;
	while (slen > 0){
		s--; slen--;
		if (!((*in_ctype_proc)(*s))){
			found = slim_true;
			goto char_found;
		}
	}
char_found:
	slim_rsplxxx_split(inout_ss, s, slen, found, 1, in_xxx);
	return found;
}
