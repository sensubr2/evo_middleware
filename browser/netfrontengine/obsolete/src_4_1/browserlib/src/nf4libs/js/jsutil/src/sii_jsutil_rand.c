/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/jsutil.h>

/*
    Integer pseudo random number generator with periods 2^128 - 1.

    The algorithm of following functions base on "Xorshift RNGs" by George Marsaglia, the Florida State University.
*/

#define jsutil_random_INITIAL_DIFFUSION_COUNT 100

sii_bool
jsutil_random_initialize(jsutil_random_state *self, sii_int in_seed)
{
    sii_int i;

    self->fX = 123456789;
    self->fY = 362436069;
    self->fZ = 521288629;
    self->fW = sii_reint_cast(sii_word, in_seed);

    /* Diffuse random values to avoid correlation to the seed value. */
    for (i = 0; i < jsutil_random_INITIAL_DIFFUSION_COUNT; i++)
        jsutil_random(self);
    return sii_true;
}

void
jsutil_random_finalize(jsutil_random_state *self)
{
}

sii_int
jsutil_random(jsutil_random_state *self)
{
    sii_word t;

    t = self->fX ^ (self->fX << 11);
    self->fX = self->fY;
    self->fY = self->fZ;
    self->fZ = self->fW;
    self->fW = (self->fW ^ (self->fW >> 19)) ^ (t ^ (t >> 8));
    return sii_reint_cast(sii_int, self->fW & jsutil_RANDOM_MAX);
}
