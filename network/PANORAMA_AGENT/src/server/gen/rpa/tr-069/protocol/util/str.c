/* LICENSE_CODE JGPL */
/* SYNC: rg/pkg/util/str.c <-> project/tools/util/str.c */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE /* For Linux's string.h */
#endif
#define OS_INCLUDE_STRING
#define OS_INCLUDE_STDARG
#define OS_INCLUDE_STD
#include <os_includes.h>

#include "str.h"
#include "alloc.h"
#include "rg_error.h"

size_t str_nlen(const char *s, size_t maxlen)
{
	int i;
	for (i=0; i<maxlen && s[i]; i++);
	return i;
}

size_t strnlen(const char *s, size_t maxlen);
#if defined(__CYGWIN__) || defined(__SUNOS__)
size_t strnlen(const char *s, size_t maxlen)
{
	return str_nlen(s, maxlen);
}
#endif

char **str_alloc(char **s)
{
	PANOS_VFree(*s);
	*s = PANOS_StrDup("");
	return s;
}

int str_cmpsub(char *s, char *sub)
{
	return strncmp(s ? s : "", sub ? sub : "", strlen(sub ? sub : ""));
}

/* like strcmp, but also handles NULL pointers */
int str_cmp(char *s1, char *s2)
{
	return strcmp(s1 ? s1 : "", s2 ? s2 : "");
}

static inline void ws_skip(char **p)
{
	while (isspace(**p))
	(*p)++;
}

/* increment *p skipping ws */
static inline void inc(char **p)
{
	(*p)++;
	ws_skip(p);
}

char *strncpyz(char *dst, char *src, int n)
{
	strncpy(dst, src, n);
	dst[n] = 0;
	return dst;
}

char *str_itoa(int num)
{
	static char ret[16];

	*ret = 0;
	snprintf(ret, sizeof(ret), "%d", num);
	return ret;
}

char *str_u32toa(uint32_t num)
{
	static char num_str[16];

	snprintf(num_str, sizeof(num_str),"%u", num);
	return num_str;
}

int str_isempty(char *s)
{
	return !s || !*s;
}

char **str_cpy(char **s, const char *str)
{
	char *tmp = *s;
	*s = strdup_null(str);
	PANOS_VFree(tmp);
	return s;
}

char **str_ncpy(char **s, char *str, size_t len)
{
	char *tmp = *s;
	*s = strndup_null(str, len);
	PANOS_VFree(tmp);
	return s;
}

char **str_cat(char **s, char *str)
{
	char *news;
	int len;
	if (!*s)
	{
	*s = PANOS_StrDup(str);
	return s;
	}
	len = strlen(*s);
	news = malloc_e(len+strlen(str)+1);
	strcpy(news, *s);
	strcpy(news+len, str);
	PANOS_VFree(*s);
	*s = news;
	return s;
}

void *strdup_log(rg_error_level_t level, const char *s)
{
	char *str;

	if (!(str = PANOS_StrDup(s)))
	rg_error(level, "strdup() failed");
	return str;
}

char **str_vprintf_full(char **s, int flags, const char *fmt, va_list ap)
{
	int rc, rc2;
	int cat_len = 0;
	char *old_s = NULL;
	va_list ap2;

	if ((flags & PRINTF_CAT) && *s)
	cat_len = strlen(*s);
	/* New version of vsnprintf returns the number of characters that would
	 * have been written if the buffer was big enough, excluding the trailing
	 * NULL.
	 */
	va_copy(ap2, ap);
#if defined(__SUNOS__)
	/* a hack for Sun OS - vsnprintf(bufsize=0) returns -1, instead of
	 * the expected formatted length. Giving it a buffer of 1 char solves
	 * this problem.
	 */
	{
		char b;
	rc = vsnprintf(&b, 1, fmt, ap2);
	}
#else
	rc = vsnprintf(NULL, 0, fmt, ap2);
#endif
	va_end(ap2);

	if (rc<0)
	rg_error(LEXIT, "Error in printf format (%s)", fmt);
	if (!cat_len)
	{
	old_s = *s;
	*s = NULL;
	}
	*s = realloc_e(*s, cat_len+rc+1);
	rc2 = vsnprintf(*s+cat_len, rc+1, fmt, ap);
	PANOS_VFree(old_s);
	if (rc2 < 0)
	rg_error(LEXIT, "Failed vnsprintf"); /* this should never happen */
	return s;
}

char **str_printf(char **s, char *fmt, ...)
{
	va_list arg;

	va_start(arg, fmt);
	str_vprintf_full(s, 0, fmt, arg);
	va_end(arg);
	return s;
}

char **str_vprintf(char **s, char *fmt, va_list ap)
{
	va_list arg;
	char **ret;

	va_copy(arg, ap);
	ret = str_vprintf_full(s, 0, fmt, arg);
	va_end(arg);
	return ret;
}

char **str_insert(char **s, int from, int nremove, const char *replace)
{
	int src_len = str_len(*s);
	int rep_len = str_len(replace);
	char *str;

	if (!*s)
	*s = PANOS_StrDup("");
	from = MIN(src_len, from);
	nremove = MIN(src_len-from, nremove);
	str = malloc_e(src_len + rep_len - nremove + 1);
	memcpy(str, *s, from);
	memcpy(str+from, replace, rep_len);
	memcpy(str+from+rep_len, *s+from+nremove, src_len-nremove-from);
	str[src_len + rep_len - nremove] = 0;
	PANOS_VFree(*s);
	*s = str;
	return s;
}

char **str_replace(char **s, char *search, char *replace)
{
	char *found;
	int i;
	int search_len = strlen(search);
	int replace_len = strlen(replace);

	if (!*s)
	return str_alloc(s);
	for (i = 0; (found = strstr(*s + i, search)); i += replace_len)
	{
	i = found-*s;
	str_insert(s, found-*s, search_len, replace);
	}
	return s;
}

char **str_free(char **s)
{
	PANOS_VFree(*s);
	*s = NULL;
	return s;
}

char *strdup_n(char *s)
{
	return s ? strdup_null(s) : NULL;
}

char *strdup_null(const char *s)
{
	return PANOS_StrDup(s ? s : "");
}

char *strndup_null(char *s, int n)
{
	int len;
	char *str;
	
	if (!s)
	return PANOS_StrDup("");
	len = str_nlen(s, n);
	str = malloc_e(len+1);
	memcpy(str, s, len);
	str[len] = 0;
	return str;
}

