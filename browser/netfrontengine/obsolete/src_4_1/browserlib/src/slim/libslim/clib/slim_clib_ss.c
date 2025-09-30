/*
	slim_clib_ss.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/* API */

void
slim_ss_skipwhite(slim_char **inout_s, slim_int *inout_len)
{
	slim_char *s;
	slim_int len;

	SLIM_ENTER(slim_ss_skipwhite);

	s = *inout_s; len = *inout_len;
	while (len > 0){
		if (!slim_iswhite(*s))
			break;
		SLIM_SS_INC(s, len);
	}
	*inout_s = s;
	*inout_len = len;
}

void
slim_ss_zapwhite(slim_char **inout_s, slim_int *inout_len)
{
	slim_char *s, *t;
	slim_int len;

	SLIM_ENTER(slim_ss_zapwhite);

	s = *inout_s; len = *inout_len;
	slim_ss_skipwhite(&s, &len);
	if (len > 0){
		t = s + len;
		while (len > 0){
			t--;
			if (!slim_iswhite(*t))
				break;
			len--;
		}
	}
	*inout_s = s;
	*inout_len = len;
}

void
slim_ss_skipdquote(slim_char **inout_s, slim_int *inout_len)
{
	slim_char *s;
	slim_int len;

	SLIM_ENTER(slim_ss_skipdquote);

	s = *inout_s; len = *inout_len;
	while (len > 0){
		if (*s != SLIM_C('"'))
			break;
		SLIM_SS_INC(s, len);
	}
	*inout_s = s;
	*inout_len = len;
}

void
slim_ss_zapdquote(slim_char **inout_s, slim_int *inout_len)
{
	slim_char *s, *t;
	slim_int len;

	SLIM_ENTER(slim_ss_zapdquote);

	s = *inout_s; len = *inout_len;
	slim_ss_skipdquote(&s, &len);
	if (len > 0){
		t = s + len;
		while (len > 0){
			t--;
			if (*t != SLIM_C('"'))
				break;
			len--;
		}
	}
	*inout_s = s;
	*inout_len = len;
}

slim_int
slim_ss_hash(slim_char *in_s, slim_int in_len)
{
	slim_int hash;

	SLIM_ENTER(slim_ss_hash);

	hash = 0;
	while (in_len > 0){
		hash += (hash ^ (hash >> 1)) + 314159 * (*in_s);
		while (hash >= 516595003)
			hash -= 516595003;
		SLIM_SS_INC(in_s, in_len);
	}
	return hash;
}

slim_int
slim_cs_hash(slim_char *in_s)
{
	slim_int c;
	slim_int hash;

	SLIM_ENTER(slim_ss_hash);

	hash = 0;
	while ((c = *in_s++) != 0){
		hash += (hash ^ (hash >> 1)) + 314159 * c;
		while (hash >= 516595003)
			hash -= 516595003;
	}
	return hash;
}

slim_int
slim_ss_ihash(slim_char *in_s, slim_int in_len)
{
	slim_int c;
	slim_int hash;

	SLIM_ENTER(slim_ss_hash);

	hash = 0;
	while (in_len > 0){
		c = slim_tolower(*in_s);
		hash += (hash ^ (hash >> 1)) + 314159 * c;
		while (hash >= 516595003)
			hash -= 516595003;
		SLIM_SS_INC(in_s, in_len);
	}
	return hash;
}

slim_int
slim_cs_ihash(slim_char *in_s)
{
	slim_int c;
	slim_int hash;

	SLIM_ENTER(slim_ss_hash);

	hash = 0;
	while ((c = *in_s++) != 0){
		c = slim_tolower(c);
		hash += (hash ^ (hash >> 1)) + 314159 * c;
		while (hash >= 516595003)
			hash -= 516595003;
	}
	return hash;
}

slim_bool
slim_ss_streq_cs(slim_char *in_s, slim_int in_slen, slim_char *in_t)
{
	return slim_ss_streq_ss(in_s, in_slen, in_t, slim_strlen(in_t));
}

slim_bool
slim_ss_streq_ss(slim_char *in_s, slim_int in_slen, slim_char *in_t, slim_int in_tlen)
{
	if (in_slen != in_tlen)
		return slim_false;
	while (in_slen-- > 0){
		if (*in_s++ != *in_t++)
			return slim_false;
	}
	return slim_true;
}

SLIM_API slim_bool
slim_ss_istreq_cs(slim_char *in_s, slim_int in_slen, slim_char *in_t)
{
	return slim_ss_istreq_ss(in_s, in_slen, in_t, slim_strlen(in_t));
}

slim_bool
slim_ss_istreq_ss(slim_char *in_s, slim_int in_slen, slim_char *in_t, slim_int in_tlen)
{
	if (in_slen != in_tlen)
		return slim_false;
	while (in_slen-- > 0){
		if (slim_tolower(*in_s++) != slim_tolower(*in_t++))
			return slim_false;
	}
	return slim_true;
}

slim_bool
slim_ss_prefix_cs(slim_char *in_s, slim_int in_slen, slim_char *in_t)
{
	return slim_ss_prefix_ss(in_s, in_slen, in_t, slim_strlen(in_t));
}

slim_bool
slim_ss_prefix_ss(slim_char *in_s, slim_int in_slen, slim_char *in_t, slim_int in_tlen)
{
	if (in_slen < in_tlen)
		return slim_false;

	while (in_tlen > 0){
		if (in_slen <= 0)
			return slim_false;
		if (*in_s != *in_t)
			return slim_false;
		SLIM_SS_INC(in_s, in_slen);
		SLIM_SS_INC(in_t, in_tlen);
	}
	return slim_true;
}

slim_bool
slim_ss_iprefix_cs(slim_char *in_s, slim_int in_slen, slim_char *in_t)
{
	return slim_ss_iprefix_ss(in_s, in_slen, in_t, slim_strlen(in_t));
}

slim_bool
slim_ss_iprefix_ss(slim_char *in_s, slim_int in_slen, slim_char *in_t, slim_int in_tlen)
{
	if (in_slen < in_tlen)
		return slim_false;

	while (in_tlen > 0){
		if (in_slen <= 0)
			return slim_false;
		if (slim_tolower(*in_s) != slim_tolower(*in_t))
			return slim_false;
		SLIM_SS_INC(in_s, in_slen);
		SLIM_SS_INC(in_t, in_tlen);
	}
	return slim_true;
}
