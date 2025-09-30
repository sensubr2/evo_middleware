
/*
 * Copyright (c) 1998 Kungliga Tekniska Högskolan
 * (Royal Institute of Technology, Stockholm, Sweden).
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the Institute nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE INSTITUTE AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE INSTITUTE OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */


/*      $OpenBSD: rindex.c,v 1.6 2005/08/08 08:05:37 espie Exp $ */
/*
 * Copyright (c) 1988 Regents of the University of California.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

/*-
 * Copyright (c) 1990, 1993
 *      The Regents of the University of California.  All rights reserved.
 *
 * This code is derived from software contributed to Berkeley by
 * Chris Torek.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */



#include <string.h>
#include <ctype.h>
#include <stddef.h>
#include "non_posix_subset_functions.h"
#include "osport.h"


#define TO_LOWER(C) (((C >= 65) && (C <= 90)) ? (C + 32) : C)

/* Case-insensitive String Comparison between s1 and s2 */
int
no_posix_strncasecmp(const char *s1, const char *s2, size_t n)
{
	int nn = (int) n;
	int ret1,ret2;

	if((s1 == NULL) || (s2 == NULL))
	{
		return 0;
	}

	ret1 = toupper((int)*s1);
	ret2 = toupper((int)*s2);

    while((nn > 0) && (ret1 == ret2))
    {
        if(*s1 == '\0')
        {
            return 0;
        }
        ret1 = toupper((int)*(++s1));
        ret2 = toupper((int)*(++s2));
        nn--;
    }
    if(nn == 0)
    {
        return 0;
    }
    return (ret1 - ret2);
}



/* 	 Locate last occurrence of character 'ch' in p */
char *
no_posix_strrchr(const char *p, int ch)
{
        char *save;

        if(p == NULL)
        {
        	return NULL;
        }

        for (save = NULL;; ++p)
        {
                if (*p == ch)
                {
                    save = (char *)p;
                }
                if (!*p)
                {
                    return(save);
                }
        }
        /* NOTREACHED */
}


/*
 * Find the first occurrence of find in s, ignore case.
 */
char *
no_posix_strcasestr(const char *s, const char *find)
{
	char c, sc;
	size_t len;
	int ret = 0;

	if((s == NULL) || (find == NULL))
	{
	return NULL;
	}
	c = *find++;
	if (c != 0)
	{
		ret = TO_LOWER((int)c);
		c = (char) ret;
		len = strlen(find);
		do
		{
				do
				{
					sc = *s++;
					if (sc == 0)
					{
						return (NULL);
					}
					ret = TO_LOWER((int)sc);
					sc = (char) ret;
				} while (sc != c);
		} while (no_posix_strncasecmp(s, find, len) != 0);
		s--;
	}
	return ((char *)s);
}


void *no_posix_memchr(const void *s, unsigned char c, size_t n)
{
    if (n != 0)
    {
        const unsigned char *p = s;

        do
        {
            if (*p++ == c)
                return ((void *)(p - 1));
        }
        while (--n != 0);
    }
    return (NULL);
}

size_t no_posix_strnlen(const char *s, size_t n)
{
    const char *p = (const char *)no_posix_memchr(s, 0, n);
    return (size_t)(p ? p - s : n);
}

extern char *no_posix_strndup(const char *__string, size_t __n)
{
    size_t strsize = no_posix_strnlen(__string, __n);
    char *newstr = (char *)osport_malloc(strsize + 1);

    strncpy(newstr, __string, strsize);
    newstr[strsize] = 0;

    return newstr;
}
