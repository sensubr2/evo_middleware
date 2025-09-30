/*
 * Copyright (c) NDS Limited 2006
 * 
 * PROPRIETARY & CONFIDENTIAL
 * 
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/* 
 * Written by J. Dubost 
 * March 2006
 */

#include <stdlib.h>

#include <upset/stdio.h>
#include <upset/initupset.h>

static int s_HTTPUpsetInitialized = 0;

HTTPUpsetMallocCallback_t Upset_malloc = (HTTPUpsetMallocCallback_t) malloc;
HTTPUpsetFreeCallback_t Upset_free = (HTTPUpsetFreeCallback_t) free;
HTTPUpsetReallocCallback_t Upset_realloc = (HTTPUpsetReallocCallback_t) realloc;


static int IsHTTPUpsetInitialized()
{
    return (s_HTTPUpsetInitialized);
}


/********************/
/* PUBLIC FUNCTIONS */
/********************/

int InitHTTPUpset(HTTPUpsetMallocCallback_t mymalloc, HTTPUpsetFreeCallback_t myfree, HTTPUpsetReallocCallback_t myrealloc)
{
    /* Already initialized, do not do it again */
    if (IsHTTPUpsetInitialized())
    {
        return (0);
    }

    /* Invalid input, return immediately */
    if (!mymalloc || !myfree || !myrealloc)
    {
        return (-1);
    }

    Upset_malloc = mymalloc;
    Upset_free = myfree;
    Upset_realloc = myrealloc;

    s_HTTPUpsetInitialized = 1;

    return (0);
}
