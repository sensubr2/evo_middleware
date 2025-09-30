/*
	slim_clib_strxxx.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/* macro */

#if SLIM_CPU_BITS == 32
#define SLIM_CLIB_STRLEN_MAGIC 0x7EFEFEFF
#elif SLIM_CPU_BITS == 64
#define SLIM_CLIB_STRLEN_MAGIC 0x7EFEFEFEFEFEFEFF
#endif

/* API */

slim_int
slim_strlen(slim_char *in_s)
{
	slim_char *s;
	slim_cpu_word *wp, n;

	SLIM_ENTER(slim_strlen);

	SLIM_ASSERT(sizeof(slim_cpu_word) == 4);

	for (s = in_s; !SLIM_ADDRESSALIGN(s, sizeof(slim_cpu_word)); s++)
		if (*s == 0)
			return s - in_s;

	/* The trick is based on carry propagation of addition */
	wp = (slim_cpu_word *)s;
	for (;;){
		n = *wp;
		if (((n + SLIM_CLIB_STRLEN_MAGIC) ^ ~n) & ~SLIM_CLIB_STRLEN_MAGIC){
			/* One of carry detection bits (0x81010100) remains unchanged after adding 0x7EFEFEFF to n */
			/* Now test where the zero byte is.
			   + All the tests fail when the most significant byte is 0x80.
			   + Cannot use bitwise-and because of endian problem.  */
			s = (slim_char *)wp;
			if (s[0] == 0) return s - in_s;
			if (s[1] == 0) return s - in_s + 1;
			if (s[2] == 0) return s - in_s + 2;
			if (s[3] == 0) return s - in_s + 3;
#if SLIM_CPU_BITS == 64
			if (s[4] == 0) return s - in_s + 4;
			if (s[5] == 0) return s - in_s + 5;
			if (s[6] == 0) return s - in_s + 6;
			if (s[7] == 0) return s - in_s + 7;
#endif
		}
		wp++;
	}
}

slim_char *
slim_strcpy(slim_char *in_s1, slim_char *in_s2)
{
	slim_char *dest;

	SLIM_ENTER(slim_strcpy);

	dest = in_s1;
	while (*in_s2 != 0)
		*dest++ = *in_s2++;
	*dest = 0;
	return in_s1;
}

slim_char *
slim_strcat(slim_char *in_s1, slim_char *in_s2)
{
	SLIM_ENTER(slim_strcat);
	slim_strcpy(in_s1 + slim_strlen(in_s1), in_s2);
	return in_s1;
}

slim_char *
slim_strncat(slim_char *in_s1, slim_char *in_s2, slim_int in_count)
{
	SLIM_ENTER(slim_strncat);
	slim_strncpy(in_s1 + slim_strlen(in_s1), in_s2, in_count);
	return in_s1;
}

slim_char *
slim_strncpy(slim_char *in_s1, slim_char *in_s2, slim_int in_count)
{
	slim_int len;
	SLIM_ENTER(slim_strncpy);

	len = slim_strlen(in_s2);
	if (in_count <= len)
		slim_memcpy(in_s1, in_s2, in_count);
	else
		slim_strcpy(in_s1, in_s2);
	return in_s1;
}

slim_int
slim_sprintf(slim_char *out_s, slim_char *format, ...)
{
	SLIM_ENTER(slim_sprintf);
	return 0;
}

slim_int
slim_sscanf(slim_char *in_s, slim_char *format, ...)
{
	SLIM_ENTER(slim_sscanf);
	return 0;
}


/* cmp */
slim_int
slim_ss_strcmpX_ss(slim_char *in_s, slim_int in_slen, slim_char *in_t, slim_int in_tlen, slim_int in_flag)
{
	slim_int diff = 0;
	slim_int c1, c2;
	slim_split_ss sss, tss;

	SLIM_SPLIT_SS_SET(sss, in_s, in_slen);
	SLIM_SPLIT_SS_SET(tss, in_t, in_tlen);

	while(sss.len > 0 && tss.len > 0){
		if(in_flag & SLIM_STRCMP_NOCASE){
			c1 = slim_tolower(sss.s[0]);
			c2 = slim_tolower(tss.s[0]);
			diff = c1 - c2;
		}else{
			diff = sss.s[0] - tss.s[0];
		}
		if(diff)
			break;
		SLIM_SS_INC(sss.s, sss.len);
		SLIM_SS_INC(tss.s, tss.len);
	}

	if(diff == 0 && sss.len != tss.len){
		diff = sss.len - tss.len;
		if(in_flag & SLIM_STRCMP_PREFIX)
			diff = SLIM_MIN(diff, 0);
	}
	return diff;
}

slim_int
slim_strcmp(slim_char *in_s, slim_char *in_t)
{
	slim_int s;

	s = *in_s;
	while (s == *in_t) {
		if (s != SLIM_C('\0')) {
			in_s++;
			in_t++;
			s = *in_s;
		} else {
			return 0;
		}
	}

	return (s - *in_t);
}

slim_int
slim_strcmp_nocase(slim_char *in_s, slim_char *in_t)
{
	slim_int s;

	s = *in_s;
	while (slim_tolower(s) == slim_tolower(*in_t)) {
		if (s != SLIM_C('\0')) {
			in_s++;
			in_t++;
			s = *in_s;
		} else {
			return 0;
		}
	}

	return (slim_tolower(s) - slim_tolower(*in_t));
}

slim_int
slim_strncmp(slim_char *in_s, slim_char *in_t, slim_int in_n)
{
	slim_int s;

	if (in_n <= 0)
		return 0;

	s = *in_s;
	while (in_n > 1 && s == *in_t) {
		if (s != SLIM_C('\0')) {
			in_s++;
			in_t++;
			in_n--;
			s = *in_s;
		} else {
			return 0;
		}
	}

	return (s - *in_t);
}

slim_int
slim_strncmp_nocase(slim_char *in_s, slim_char *in_t, slim_int in_n)
{
	slim_int s;

	if (in_n <= 0)
		return 0;

	s = *in_s;
	while (in_n > 1 && slim_tolower(s) == slim_tolower(*in_t)) {
		if (s != SLIM_C('\0')) {
			in_s++;
			in_t++;
			in_n--;
			s = *in_s;
		} else {
			return 0;
		}
	}

	return (slim_tolower(s) - slim_tolower(*in_t));
}



slim_char * 
slim_strstr(slim_char *s1, slim_char *s2)
{
	slim_int i;
	if ((slim_nil == s1) || (slim_nil == s2))
		return slim_nil;
	
	for(; *s1; s1++)
	{
		for(i=0; *s1 && *s2; s1++, s2++, i++)
		{
			if(!(*s1==*s2))
			{
				s1-=i;
				s2-=i;
				break;
			} else if(!(*(s2+1))) {
				return s1-i;
			}
		}
	}
	return slim_nil;
}

slim_char * 
slim_strstr_nocase(slim_char *s1, slim_char *s2)
{
	slim_int i;
	if ((slim_nil == s1) || (slim_nil == s2))
		return slim_nil;
	
	for(; *s1; s1++)
	{
		for(i=0; *s1 && *s2; s1++, s2++, i++)
		{
			if(!(slim_tolower(*s1)==slim_tolower(*s2)))
			{
				s1-=i;
				s2-=i;
				break;
			} else if(!(*(s2+1))) {
				return s1-i;
			}
		}
	}
	return slim_nil;
}

