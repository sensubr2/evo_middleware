/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Nam      : IRIS-IMPL
*  Task/Module Name : test
*  File Name        : safec-mock.c
*  Author           : Pravin Chenthilkumar
*  Originated       :
*  Description      : Provides MOCK/FAKE implementation for SafeC functions
*                     used inside IRIS-IMPL
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
#include "fusionsafec.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */


/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */


/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */


/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/*============================================================================*/
errno_t memset_s (void *s, rsize_t smax, int c, rsize_t n)
{
    memset(s, c, n);
    return EOK;
}

/*============================================================================*/
errno_t memcpy_s(void * __restrict__ dest, rsize_t dmax,
                const void * __restrict__ src, rsize_t n)
{
    memcpy(dest, src, n);
    return EOK;
}

errno_t  strcpy_s (char *__restrict__ dest, rsize_t dmax, const char * __restrict__ src)
{
    strcpy(dest,src);
    return EOK;
}

errno_t strcmp_s (const char *s1, rsize_t s1max,
            const char *s2, int *indicator)
{
    *indicator = strcmp(s1,s2);
    return EOK;
}
/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

