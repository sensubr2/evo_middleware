/******************************************************************************\

   Copyright (c) Cisco Video Technologies Limited 2015

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   Cisco Video Technologies Limited and
   may not be used except in accordance with the terms
   of the licence that you have entered into with Cisco Video Technologies Limited.
   Use of this material without an express licence from
   Cisco Video Technologies Limited shall be an infringement
   of copyright and any other intellectual
   property rights that may be incorporated with this material.
   ==============================================================================
   Module Name       : memmem.c
   Originated On     : 2015-11-17
   $Version          : 1.0         $$From:                $$By:                 $
   ==============================================================================
   \Implementation Details:
   This implementation is for binary string search. This algorithm is based on the
   modified Native Pattern Searching algorithm(ref:
   http://www.geeksforgeeks.org/pattern-searching-set-4-a-naive-string-matching-algo-question/)
\******************************************************************************/
#include <string.h>

void *NDS_HTTP_memmem(const void *haystack, size_t n, const void *needle, size_t m);

void *NDS_HTTP_memmem(const void *haystack, size_t n, const void *needle, size_t m)
{
    /* detect invalid arguments */
    if ( haystack == NULL || needle == NULL || n == 0 || m == 0 || (n < m))
        return NULL;

    const char*  x = (const char*) haystack;
    const char*  y = (const char*) needle;
    int i = 0;

    while (i <= n - m)
    {
        int j;

        /* For current index i, check for needle match */
        for (j = 0; j < m; j++)
            if (x[i+j] != y[j])
                break;

        /* if y[0...m-1] = x[i, i+1, ...i+m-1] */
        if (j == m)
            return (void *)(x+i); /* Needle found */
        else if (j == 0)
            i = i + 1;
        else
            i = i + j; /* slide the pattern by j */
    }

    /* Not found */
    return NULL;
}
