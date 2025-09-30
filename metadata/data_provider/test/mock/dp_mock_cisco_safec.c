#include "safe_lib.h"

errno_t
strcmp_s (const char *s1, rsize_t s1max,
          const char *s2, int *indicator)
{
    size_t s1_size;

    if (indicator == NULL) {
        return (EINVAL);
    }
    *indicator = -1;

    if (s1 == NULL) {
        return (EINVAL);
    }

    if (s2 == NULL) {
        return (EINVAL);
    }

    if (s1max == 0) {
        return (EINVAL);
    }

    if (s1max > RSIZE_MAX_STR) {
        return (EINVAL);
    }

    s1_size = strnlen(s1, s1max);

    if (s1[s1_size] != '\0') {
        return (EINVAL);
    }

    *indicator = strcmp(s1, s2);
    return (EOK);
}

errno_t
strncmp_s (const char *s1, rsize_t s1max,
          const char *s2, rsize_t n, int *indicator)
{
    size_t s1_size;

    if (indicator == NULL) {
        return (EINVAL);
    }
    *indicator = -1;

    if (s1 == NULL) {
        return (EINVAL);
    }

    if (s2 == NULL) {
        return (EINVAL);
    }

    if (s1max == 0) {
        return (EINVAL);
    }

    if (s1max > RSIZE_MAX_STR) {
        return (EINVAL);
    }

    s1_size = strnlen(s1, s1max);
    if (s1[s1_size] != '\0') {
        return (EINVAL);
    }

    if (n > RSIZE_MAX_STR) {
        return (EINVAL);
    }

    if (n > s1_size) {
        return (EINVAL);
    }

    *indicator = strncmp(s1, s2, n);

    return (EOK);
}

#ifndef CISCOSAFEC_NO_MS_OVERLAP
errno_t
strncpy_s (char *  __restrict__ dest, rsize_t dmax,
           const char *  __restrict__ src, rsize_t n)
{

    rsize_t m;

    if (dest == NULL) {
        return (EINVAL);
    }

    if (dmax == 0) {
        return (EINVAL);
    }

    if (dmax > RSIZE_MAX_STR) {
        return (EINVAL);
    }

    if (src == NULL) {
        return (EINVAL);
    }

    if (n > RSIZE_MAX_STR) {
        return (EINVAL);
    }

    if (n >= dmax) {
        m = strnlen(src, dmax);
    } else {
        m = n;
    }

    if (m >= dmax) {
        return (EINVAL);
    }

    /*
     * overlap is undefined behavior, do not allow
     */
    if ((((uintptr_t)dest > (uintptr_t)src) &&
        ((uintptr_t)dest <= (uintptr_t)(src+m))) ||
        (((uintptr_t)src > (uintptr_t)dest) &&
         ((uintptr_t)src <= (uintptr_t)(dest+m))) ||
        ((uintptr_t)dest == (uintptr_t)src)) {
        return (EINVAL);
    }

    /*
     * now perform the copy
     */
    strncpy(dest, src, m);
    /* must null terminate string */
    dest[m] = '\0';

    return (EOK);
}

size_t
strnlen_s (const char *s, size_t maxsize)
{

    if (s == NULL) {
        return (0);
    }
    return (strnlen(s, maxsize));

}

errno_t
strncat_s (char * __restrict__ dest, rsize_t dmax,
           const char *  __restrict__ src, rsize_t n)
{
    rsize_t m, allowed_size, dest_size;
    char *dest_end;

    if (dest == NULL) {
        invoke_safe_str_constraint_handler("strncat_s: dest is null",
                   NULL, EINVAL);
        return (EINVAL);
    }

    if (dmax == 0) {
        invoke_safe_str_constraint_handler("strncat_s: dmax is 0",
                   NULL, EINVAL);
        return (EINVAL);
    }

    if (dmax > RSIZE_MAX_STR) {
        invoke_safe_str_constraint_handler("strncat_s: dmax exceeds max",
                   NULL, EINVAL);
        return (EINVAL);
    }

    if (src == NULL) {
        invoke_safe_str_constraint_handler("strncat_s: src is null",
                   NULL, EINVAL);
        return (EINVAL);
    }

    if (n > RSIZE_MAX_STR) {
        invoke_safe_str_constraint_handler("strncat_s: n exceeds max",
                   NULL, EINVAL);
        return (EINVAL);
    }

    dest_size = strnlen(dest, dmax);
    dest_end = dest + dest_size;

     allowed_size = dmax - dest_size;
     if (n >= allowed_size) {
        m = strnlen(src, allowed_size);
    } else {
        m = n;
    }

    if (m >= allowed_size) {
        invoke_safe_str_constraint_handler("strncat_s: not enough space for src",
                                           NULL,  EINVAL);
        return (EINVAL);
    }
    /*
     * overlap is undefined behavior, do not allow
     */
    if ((((uintptr_t)dest > (uintptr_t)src) &&
         ((uintptr_t)dest <= (uintptr_t)(src+m))) ||
        (((uintptr_t)src > (uintptr_t)dest) &&
         ((uintptr_t)src <= (uintptr_t)(dest_end+m)))) {
        invoke_safe_str_constraint_handler("strncat_s: overlap undefined",
                   NULL, EINVAL);
        return (EINVAL);
    }

    strncat(dest, src, m);
    return(EOK);

}

#endif

errno_t
strstr_s (char *s1, rsize_t s1max,
          const char *s2, rsize_t s2max, char **substring)
{

    size_t s1_size, s2_size;


    if (substring == NULL) {
        return (EINVAL);
    }
    *substring = NULL;

    if (s1 == NULL) {
        return (EINVAL);
    }

    if (s1max == 0) {
        return (EINVAL);
    }

    if (s1max > RSIZE_MAX_STR) {
        return (EINVAL);
    }

    if (s2 == NULL) {
        return (EINVAL);
    }

    if (s2max == 0) {
        return (EINVAL);
    }

    if (s2max > RSIZE_MAX_STR) {
        return (EINVAL);
    }

    /*
     * s2 points to a string with zero length, or
     * s2 equals s1, return s1
     */
    if (*s2 == '\0' || s1 == s2) {
        *substring = s1;
        return (EOK);
    }

    s1_size = strnlen(s1,s1max);
    if (s1[s1_size] != '\0') {
        return (EINVAL);
    }

    s2_size = strnlen(s2, s2max);
    if (s2[s2_size] != '\0') {
        return (EINVAL);
    }

    /*
     * If needle > haystack, it won't find match.
     */
    if (s2_size > s1_size) {
        return (ESRCH);
    }

    *substring = strstr(s1,s2);

    if (*substring == NULL) {
        return (ESRCH);
    }
    return (EOK);
}

errno_t
strcpy_s (char *__restrict__ dest, rsize_t dmax, const char * __restrict__ src)
{

    rsize_t m;

    if (dest == NULL) {
        invoke_safe_str_constraint_handler("strcpy_s: dest is null",
                   NULL, EINVAL);
        return (EINVAL);
    }

    if (dmax == 0) {
        invoke_safe_str_constraint_handler("strcpy_s: dmax is 0",
                   NULL, EINVAL);
        return (EINVAL);
    }

    if (dmax > RSIZE_MAX_STR) {
        invoke_safe_str_constraint_handler("strcpy_s: dmax exceeds max",
                   NULL, EINVAL);
        return (EINVAL);
    }

    if (src == NULL) {
        invoke_safe_str_constraint_handler("strcpy_s: src is null",
                   NULL, EINVAL);
        return (EINVAL);
    }

    m = strnlen(src, dmax);

    if (m >= dmax) {
        invoke_safe_str_constraint_handler("strcpy_s: not enough space for src",
                                           NULL,  EINVAL);
        return (EINVAL);
    }


    /*
     * overlap is undefined behavior, do not allow
     */
    if ((((uintptr_t)dest > (uintptr_t)src) &&
        ((uintptr_t)dest <= (uintptr_t)(src+m))) ||
        (((uintptr_t)src > (uintptr_t)dest) &&
        ((uintptr_t)src <= (uintptr_t)(dest+m))) ||
         ((uintptr_t)dest == (uintptr_t)src)) {
        invoke_safe_str_constraint_handler("strcpy_s: overlap undefined",
                   NULL, EINVAL);
        return (EINVAL);
    }

    /*
     * now perform the copy
     */
    strcpy(dest, src);

    return (EOK);

}

void invoke_safe_str_constraint_handler (const char *msg,
                                  void *ptr,
                                  errno_t error)
{
    errno = error;
}


errno_t
memset_s (void *s, rsize_t smax, int c, rsize_t n)
{
    if (s == NULL) {
        return (EINVAL);
    }

    if (smax > RSIZE_MAX_MEM) {
        return (EINVAL);
    }
    if (n > RSIZE_MAX_MEM) {
        memset(s, c, smax);
        return (EINVAL);
    }

    if (n > smax ) {
        memset(s, c, smax);
        return (EINVAL);
    }

    memset(s, c, n);

    return (EOK);
}

char*
strtok_s (char *  __restrict__ s1, rsize_t *  __restrict__ s1max,
          const char * __restrict__ s2, char **  __restrict__ ptr)
{
    return strtok(s1, s2);
}

errno_t
memcpy_s (void * __restrict__ dest, rsize_t dmax,
          const void * __restrict__ src, rsize_t n)
{

    uint8_t *dp;
    const uint8_t  *sp;

    dp = dest;
    sp = src;

    if (dp == NULL) {
        return (EINVAL);
    }

    if (dmax > RSIZE_MAX_MEM) {
        return (EINVAL);
    }

    if (n > RSIZE_MAX_MEM) {
        return (EINVAL);
    }

    if (n > dmax) {
        return (EINVAL);
    }

    if (sp == NULL) {
        return (EINVAL);
    }


    /*
     * overlap is undefined behavior, do not allow
     */
    if( (((uintptr_t)dp > (uintptr_t)sp) &&
        ((uintptr_t)dp < (uintptr_t)(sp+n))) ||
        (((uintptr_t)sp > (uintptr_t)dp) &&
        ((uintptr_t)sp < (uintptr_t)(dp+dmax))) ) {
        return (EINVAL);
    }

    /*
     * now perform the copy
     */
    if (n != 0 && dp != sp) {
        memcpy(dp, sp, n);;
    }

    return (EOK);
}

errno_t
strfirstchar_s (char *s, rsize_t smax, char c, char **first)
{
    size_t s_size;

    if (first == NULL) {
        invoke_safe_str_constraint_handler("strfirstchar_s: index is null",
                   NULL, EINVAL);
        return (EINVAL);
    }
    *first = NULL;

    if (s == NULL) {
        invoke_safe_str_constraint_handler("strfirstchar_s: s is null",
                   NULL, EINVAL);
        return (EINVAL);
    }

    if (smax == 0 ) {
        invoke_safe_str_constraint_handler("strfirstchar_s: smax is 0",
                   NULL, EINVAL);
        return (EINVAL);
    }

    if (smax > RSIZE_MAX_STR) {
        invoke_safe_str_constraint_handler("strfirstchar_s: smax exceeds max",
                   NULL, EINVAL);
        return (EINVAL);
    }

    s_size = strnlen(s, smax);
    if (s[s_size] != '\0') {
        invoke_safe_str_constraint_handler(
                      "strfirstchar_s: s is unterminated",
                       NULL, EINVAL);
        return (EINVAL);
    }


    *first = strchr(s, c);

    if (*first) {
        return (EOK);
    }
    return(ESRCH);

}

errno_t
strlastchar_s(char *s, rsize_t smax, char c, char **last)
{
    size_t s_size;

    if (last == NULL) {
        invoke_safe_str_constraint_handler("strlastchar_s: last is null",
                   NULL, EINVAL);
        return (EINVAL);
    }
    *last = NULL;

    if (s == NULL) {
        invoke_safe_str_constraint_handler("strlastchar_s: s is null",
                   NULL, EINVAL);
        return (EINVAL);
    }

    if (smax == 0 ) {
        invoke_safe_str_constraint_handler("strlastchar_s: smax is 0",
                   NULL, EINVAL);
        return (EINVAL);
    }

    if (smax > RSIZE_MAX_STR) {
        invoke_safe_str_constraint_handler("strlastchar_s: smax exceeds max",
                   NULL, EINVAL);
        return (EINVAL);
    }

    s_size = strnlen(s, smax);
    if (s[s_size] != '\0') {
        invoke_safe_str_constraint_handler(
                      "strlastchar_s: s is unterminated",
                       NULL, EINVAL);
        return (EINVAL);
    }

   *last = strrchr(s, c);

    if (*last) {
        return (EOK);
    }
    return(ESRCH);


}

errno_t
strcat_s (char * __restrict__ dest, rsize_t dmax,
          const char * __restrict__  src)
{
    rsize_t m, n, dest_size;
    char *dest_end;


    if (dest == NULL) {
        invoke_safe_str_constraint_handler("strcat_s: dest is null",
                   NULL, EINVAL);
        return (EINVAL);
    }

    if (dmax == 0) {
        invoke_safe_str_constraint_handler("strcat_s: dmax is 0",
                   NULL, EINVAL);
        return (EINVAL);
    }

    if (dmax > RSIZE_MAX_STR) {
        invoke_safe_str_constraint_handler("strcat_s: dmax exceeds max",
                   NULL, EINVAL);
        return (EINVAL);
    }

    if (src == NULL) {
        invoke_safe_str_constraint_handler("strcat_s: src is null",
                   NULL, EINVAL);
        return (EINVAL);
    }

    dest_size = strnlen(dest, dmax);
    dest_end = dest + dest_size;

    m = dmax - dest_size;

    n = strnlen(src, m);



    if (n >= m) {
        invoke_safe_str_constraint_handler("strcat_s: not enough space for src",
                                           NULL,  EINVAL);
        return (EINVAL);
    }



    /*
     * overlap is undefined behavior, do not allow
     */
    if( (((uintptr_t)dest > (uintptr_t)src) &&
        ((uintptr_t)dest <= (uintptr_t)(src+n))) ||
        (((uintptr_t)src > (uintptr_t)dest) &&
        ((uintptr_t)src <= (uintptr_t)(dest_end+n))) ) {
        invoke_safe_str_constraint_handler("strcat_s: overlap undefined",
                   NULL, EINVAL);
        return (EINVAL);
    }

    strcat(dest, src);

    return (EOK);

}

