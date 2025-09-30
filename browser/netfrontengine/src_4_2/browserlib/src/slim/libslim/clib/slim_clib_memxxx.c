/*
	slim_clib_memxxx.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef STB_PATCHES_157
#include <string.h>
#endif

/* macro */

#if SLIM_CPU_BITS == 32
#define SLIM_CLIB_MEMCHR_MAGIC 0x7EFEFEFF
#elif SLIM_CPU_BITS == 64
#define SLIM_CLIB_MEMCHR_MAGIC 0x7EFEFEFEFEFEFEFF
#endif

#if SLIM_CPU_BITS == 32
#define SLIM_CLIB_MEMXXX_SHIFT 2
#define S
#elif SLIM_CPU_BITS == 64
#define SLIM_CLIB_MEMXXX_SHIFT 3
#endif



#ifdef STB_PATCHES_157

/* using platform functions as alternative API for more speed */

void * slim_memchr(void *in_buf, slim_int in_c, slim_int in_count) {
	return (void *) memchr(in_buf, in_c, in_count);
}

void * slim_imemchr(void *in_buf, slim_int in_c, slim_int in_count) {
	void* p = (void *) memchr(in_buf, slim_tolower(in_c), in_count);
	void* q = (void *) memchr(in_buf, slim_toupper(in_c), in_count);
	return  (p ? p : q);
}

void * slim_memcpy(void *in_dest, void *in_src, slim_int in_count) {
#ifdef STB_PATCHES_184
	return (void *) slimMemoryAltMemCpy(in_dest, in_src, in_count);
#else
	return memmove(in_dest, in_src, in_count);
#endif
}

void * slim_memmove(void *in_dest, void *in_src, slim_int in_count) {
	return memmove(in_dest, in_src, in_count);
}

void * slim_memset(void *in_dest, slim_int in_c, slim_int in_count) {
	return memset(in_dest, in_c, in_count);
}

slim_int slim_memcmp(void *in_buf1, void *in_buf2, slim_int in_count) {
	return memcmp(in_buf1, in_buf2, in_count);
}


#else /* not defined STB_PATCHES_157*/


/* API */

void *
slim_memchr(void *in_buf, slim_int in_c, slim_int in_count)
{
	slim_byte *p;
	slim_cpu_word *wp, cccc, n;
	
	SLIM_ENTER(slim_memchr);

	/* Test a few bytes to make p aligned */
	for (p = in_buf; in_count > 0 && !SLIM_ADDRESSALIGN(p, sizeof(slim_cpu_word)); p++, in_count--)
		if (*p == in_c)
			return p;

	/* The trick is based on carry propagation of addition */
	wp = (slim_cpu_word *)p;
	cccc = (slim_cpu_word)(in_c | (in_c << 8));
	cccc |= cccc << 16;
#if SLIM_CPU_BITS == 64
	cccc |= cccc << 32;
#endif
	while (in_count >= sizeof(slim_cpu_word)){
		n = *wp ^ cccc;	/* Set the bytes containing in_c to zero */
		if (((n + SLIM_CLIB_MEMCHR_MAGIC) ^ ~n) & ~SLIM_CLIB_MEMCHR_MAGIC){
			/* One of carry detection bits (0x81010100) remains unchanged after adding 0x7EFEFEFF to n */
			/* Now test where the zero byte is.
			   + All the tests fail when the most significant byte is 0x80.
			   + Cannot use bitwise-and because of endian problem.  */
			p = (slim_byte *)wp;
			if (p[0] == in_c)
				return p;
			if (p[1] == in_c)
				return p + 1;
			if (p[2] == in_c)
				return p + 2;
			if (p[3] == in_c)
				return p + 3;
#if SLIM_CPU_BITS == 64
			if (p[4] == in_c)
				return p + 4;
			if (p[5] == in_c)
				return p + 5;
			if (p[6] == in_c)
				return p + 6;
			if (p[7] == in_c)
				return p + 7;
#endif
		}
		wp++; in_count -= sizeof(slim_cpu_word);
	}

	for (p = (slim_byte *)wp; in_count > 0; p++, in_count--)
		if (*p == in_c)
			return p;
	return slim_nil;
}

#ifdef STB_PATCHES_131
/* as of NF352 20100216 this function is not used in the browser core therefore is disabled */
#else /*STB_PATCHES_131*/
#error	'Do not use this function ! Rewrite it ! slim_tolower from an unsigned int gives unpredictable results'
void *
slim_imemchr(void *in_buf, slim_int in_c, slim_int in_count)
{
	slim_byte *p;
	slim_cpu_word *wp, cccc, n;
	
	SLIM_ENTER(slim_imemchr);

	in_c = slim_tolower(in_c);

	/* Test a few bytes to make p aligned */
	for (p = in_buf; in_count > 0 && !SLIM_ADDRESSALIGN(p, sizeof(slim_cpu_word)); p++, in_count--)
		if (slim_tolower(*p) == in_c)
			return p;

	/* The trick is based on carry propagation of addition */
	wp = (slim_cpu_word *)p;
	cccc = (slim_cpu_word)(in_c | (in_c << 8));
	cccc |= cccc << 16;
#if SLIM_CPU_BITS == 64
	cccc |= cccc << 32;
#endif
	while (in_count >= sizeof(slim_cpu_word)){
		n = slim_tolower(*wp) ^ cccc;	/* Set the bytes containing in_c to zero */
		if (((n + SLIM_CLIB_MEMCHR_MAGIC) ^ ~n) & ~SLIM_CLIB_MEMCHR_MAGIC){
			/* One of carry detection bits (0x81010100) remains unchanged after adding 0x7EFEFEFF to n */
			/* Now test where the zero byte is.
			   + All the tests fail when the most significant byte is 0x80.
			   + Cannot use bitwise-and because of endian problem.  */
			p = (slim_byte *)wp;
			if (slim_tolower(p[0]) == in_c)
				return p;
			if (slim_tolower(p[1]) == in_c)
				return p + 1;
			if (slim_tolower(p[2]) == in_c)
				return p + 2;
			if (slim_tolower(p[3]) == in_c)
				return p + 3;
#if SLIM_CPU_BITS == 64
			if (slim_tolower(p[4]) == in_c)
				return p + 4;
			if (slim_tolower(p[5]) == in_c)
				return p + 5;
			if (slim_tolower(p[6]) == in_c)
				return p + 6;
			if (slim_tolower(p[7]) == in_c)
				return p + 7;
#endif
		}
		wp++; in_count -= sizeof(slim_cpu_word);
	}

	for (p = (slim_byte *)wp; in_count > 0; p++, in_count--)
		if (slim_tolower(*p) == in_c)
			return p;
	return slim_nil;
}
#endif /*STB_PATCHES_131*/

slim_int
slim_memcmp(void *in_buf1, void *in_buf2, slim_int in_count)
{
	slim_byte *p, *q;
	slim_cpu_word *pp, *qq;
	slim_int n;

	SLIM_ENTER(slim_memcmp);

	p = in_buf1; q = in_buf2;

	if (in_count > 4){
		/* Compare a few bytes to make d aligned */
		for (; !SLIM_ADDRESSALIGN(p, sizeof(slim_cpu_word)); in_count--){
			/* No need to test in_count > 0 (guaranteed by the if statement above) */
			if (*p != *q)
				return *p < *q ? -1 : 1;
			p++; q++;
		}
		if (SLIM_ADDRESSALIGN(q, sizeof(slim_cpu_word))){
			/* Compare one cpu word at a time */
			n = in_count >> SLIM_CLIB_MEMXXX_SHIFT;
			pp = (slim_cpu_word *)p; qq = (slim_cpu_word *)q;
			for (; n > 0; n--){
				if (*pp != *qq){
					in_count = 4;
					goto byte_compare;	/* jump to strange place...dirty */
				}
				pp++; qq++;
			}
			in_count &= sizeof(slim_cpu_word) - 1;
byte_compare:
			p = (slim_byte *)pp; q = (slim_byte *)qq;
		}
	}

	for (; in_count > 0; in_count--){
		if (*p != *q)
			return *p < *q ? -1 : 1;
		p++; q++;
	}
	return 0;
}

#ifdef SLIM_CONFIG_OPTIMIZE_MEMXXX
typedef struct block16_ {
	slim_byte fByte[16];
} block16;

typedef struct block48_ {
	slim_byte fByte[48];
} block48;

typedef struct block36_ {
	slim_byte fByte[36];
} block36;

typedef struct block52_ {
	slim_byte fByte[52];
} block52;

typedef struct block128_ {
	slim_byte fByte[128];
} block128;
#endif
void *
slim_memcpy(void *in_dest, void *in_src, slim_int in_count)
{
	slim_int n;
	slim_byte *d, *s;
	slim_cpu_word *dd, *ss;

	SLIM_ENTER(slim_memcpy);

#ifdef SLIM_CONFIG_OPTIMIZE_MEMXXX
	switch (in_count) {
	case 16:
		*((block16*)in_dest) = *((block16*)in_src);
		return in_dest;
	case 128:
		*((block128*)in_dest) = *((block128*)in_src);
		return in_dest;
	case 48:
		*((block48*)in_dest) = *((block48*)in_src);
		return in_dest;
	case 1:
		*((slim_byte*)in_dest) = *((slim_byte*)in_src);
		return in_dest;
	case 36:
		*((block36*)in_dest) = *((block36*)in_src);
		return in_dest;
	case 52:
		*((block52*)in_dest) = *((block52*)in_src);
		return in_dest;
	default:
		break;
	}
#endif
	d = in_dest; s = in_src;
	if (in_count >= sizeof(slim_cpu_word) * 4){
#ifdef SLIM_CONFIG_OPTIMIZE_MEMXXX
		n = sizeof(slim_cpu_word) - ((slim_addr_word)(d)&(slim_addr_word)(sizeof(slim_cpu_word)-1));
		/* No need to test n >= 0 */
		if (SLIM_ADDRESSALIGN(s+n, sizeof(slim_cpu_word))){
			/* Copy a few bytes to make d aligned */
			in_count -= n;
			for (; n; n--){
				*d++ = *s++;
			}
			/* Copy 4 cpu words at a time */
			n = in_count >> (SLIM_CLIB_MEMXXX_SHIFT + 2);
			dd = (slim_cpu_word *)d; ss = (slim_cpu_word *)s;
			for (; n > 0; n--){
				dd[0] = ss[0]; dd[1] = ss[1];
				dd[2] = ss[2]; dd[3] = ss[3];
				dd += 4; ss += 4;
			}
			in_count &= sizeof(slim_cpu_word) * 4 - 1;
			/* Copy one cpu word at a time */
			n = in_count >> SLIM_CLIB_MEMXXX_SHIFT;
			for (; n > 0; n--) {
				*dd++ = *ss++;
			}
			in_count &= sizeof(slim_cpu_word) - 1;
			/* Copy the remaining bytes (fall out of the loop) */
			d = (slim_byte *)dd; s = (slim_byte *)ss;
		}
#else
		/* Copy a few bytes to make d aligned */
		for (; !SLIM_ADDRESSALIGN(d, sizeof(slim_cpu_word)); in_count--){
			/* No need to test in_count > 0 (guaranteed by the if statement above) */
			*d++ = *s++;
		}
		if (SLIM_ADDRESSALIGN(s, sizeof(slim_cpu_word))){
			/* Copy 4 cpu words at a time */
			n = in_count >> (SLIM_CLIB_MEMXXX_SHIFT + 2);
			dd = (slim_cpu_word *)d; ss = (slim_cpu_word *)s;
			for (; n > 0; n--){
				dd[0] = ss[0]; dd[1] = ss[1];
				dd[2] = ss[2]; dd[3] = ss[3];
				dd += 4; ss += 4;
			}
			in_count &= sizeof(slim_cpu_word) * 4 - 1;
			/* Copy one cpu word at a time */
			n = in_count >> SLIM_CLIB_MEMXXX_SHIFT;
			for (; n > 0; n--)
				*dd++ = *ss++;
			in_count &= sizeof(slim_cpu_word) - 1;
			/* Copy the remaining bytes (fall out of the loop) */
			d = (slim_byte *)dd; s = (slim_byte *)ss;
		}
#endif
	}

	for (; in_count > 0; in_count--)
		*d++ = *s++;

	return in_dest;
}

void *
slim_memmove(void *in_dest, void *in_src, slim_int in_count)
{
	slim_byte *d, *s;
	slim_cpu_word *dd, *ss;
	slim_int n;

	SLIM_ENTER(slim_memmove);

	d = in_dest; s = in_src;

	if (d != s){
		if (s < d && d < s + in_count){
			d += in_count; s += in_count;
			if (in_count >= sizeof(slim_cpu_word) * 4){
				/* Copy a few bytes to make d aligned */
				for (; !SLIM_ADDRESSALIGN(d, sizeof(slim_cpu_word)); in_count--){
					/* No need to test in_count > 0 (guaranteed by the if statement above) */
					*--d = *--s;
				}
				if (SLIM_ADDRESSALIGN(s, sizeof(slim_cpu_word))){
					/* Copy 4 cpu words at a time */
					n = in_count >> (SLIM_CLIB_MEMXXX_SHIFT + 2);
					dd = (slim_cpu_word *)d; ss = (slim_cpu_word *)s;
					for (; n > 0; n--){
						dd -= 4; ss -= 4;
						/* Copy 4 words in reverse order */
						dd[3] = ss[3]; dd[2] = ss[2];
						dd[1] = ss[1]; dd[0] = ss[0];
					}
					in_count &= sizeof(slim_cpu_word) * 4 - 1;
					/* Copy one cpu word at a time */
					n = in_count >> SLIM_CLIB_MEMXXX_SHIFT;
					for (; n > 0; n--)
						*--dd = *--ss;
					in_count &= sizeof(slim_cpu_word) - 1;
					/* Copy the remaining bytes (fall out of the loop) */
					d = (slim_byte *)dd; s = (slim_byte *)ss;
				}
			}
			for (; in_count > 0; in_count--)
				*--d = *--s;
		}else{
			slim_memcpy(d, s, in_count);
		}
	}
	return in_dest;
}

void *
slim_memset(void *in_dest, slim_int in_c, slim_int in_count)
{
	slim_cpu_word cccc, *dd;
	slim_byte *d;
	slim_int n;

	SLIM_ENTER(slim_memset);

	d = in_dest;

	if (in_count > 4){
		/* Set a few bytes to make d aligned */
		for (; !SLIM_ADDRESSALIGN(d, sizeof(slim_cpu_word)); d++, in_count--){
			/* No need to test in_count > 0 (guaranteed by the if statement above) */
			*d = (slim_byte)in_c;
		}
		cccc = (slim_cpu_word)(in_c | (in_c << 8));
		cccc |= cccc << 16;
#if SLIM_CPU_BITS == 64
		cccc |= cccc << 32;
#endif
		/* Set 4 cpu words at a time */
		n = in_count >> (SLIM_CLIB_MEMXXX_SHIFT + 2);
		dd = (slim_cpu_word *)d;
		for (; n > 0; n--){
			dd[0] = cccc; dd[1] = cccc;
			dd[2] = cccc; dd[3] = cccc;
			dd += 4;
		}
		in_count &= sizeof(slim_cpu_word) * 4 - 1;
		/* Set one cpu word at a time */
		n = in_count >> SLIM_CLIB_MEMXXX_SHIFT;
		for (; n > 0; n--)
			*dd++ = cccc;
		in_count &= sizeof(slim_cpu_word) - 1;
		/* Set the remaining bytes (fall out of the loop) */
		d = (slim_byte *)dd;
	}

	for (; in_count > 0; in_count--)
		*d++ = (slim_byte)in_c;

	return in_dest;
}

#endif /*not defined STB_PATCHES_157*/
