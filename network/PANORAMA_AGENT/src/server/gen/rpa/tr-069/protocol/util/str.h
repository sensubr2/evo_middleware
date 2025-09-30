/* LICENSE_CODE JGPL */
/* SYNC: rg/pkg/util/str.h <-> project/tools/util/str.h */

#ifndef _STR_H_
#define _STR_H_

#include <string.h>
#include <stdarg.h>
#include <sys/types.h>

#include "rg_error.h"

int str_isempty(char *s);
/* Compare start of s with string sub */
int str_cmpsub(char *s, char *sub);
/* like strcmp, but also handles NULL pointers */
int str_cmp(char *s1, char *s2);

/* Copy at most 'size' characters from 'src' to 'dst'. 'size' is the size
 * of 'dst' MINUS 1 for the trailing '\0'.
 * Therefore, even if 'size' is 0, 'dst' must be at least 1 byte long in
 * order to accomodate the trailing '\0'.
 */
char *strncpyz(char *dst, char *src, int size);

char *str_u32toa(uint32_t num);
char *str_itoa(int i);
#define itoa(i) str_itoa(i)

#ifndef _DARWIN_C_SOURCE
char *strnstr(char *haystack, char *needle, int n);
#endif

char **str_cpy(char **s, const char *str);
char **str_ncpy(char **s, char *str, size_t len);
char **str_cat(char **s, char *str);
char **str_strcpytok(char **s, char *str, char *delim);

#define PRINTF_CAT	1

char **str_printf(char **s, char *fmt, ...)
	__attribute__((__format__(__printf__, 2, 3)));
char **str_vprintf(char **s, char *fmt, va_list ap)
	__attribute__((nonnull(3)));
char **str_vprintf_full(char **s, int flags, const char *fmt, va_list ap)
	__attribute__((nonnull(4)));

void *strdup_log(rg_error_level_t level, const char *s);

#define strdup_e(s) ((char*)strdup_log(LEXIT, (s)))
#define str_len(s) ((s)? strlen((s)) : 0)

size_t str_nlen(const char *s, size_t maxlen);

char **str_alloc(char **s);

/* insert the replace string to str starting from "from". nremove chars are
 * removed from str */
char **str_insert(char **s, int from, int nremove, const char *replace);

/* replace multiple sub-string search from str with replace */
char **str_replace(char **s, char *search, char *replace);

/* if s is null the function will return null */
char *strdup_n(char *s);

/* if s is null the function will return an empty string */
char *strdup_null(const char *s);
char *strndup_null(char *s, int n);

char **str_free(char **s);

/* if text begins with token, return pointer to the next character in text
 * otherwise return NULL
 */

#endif

