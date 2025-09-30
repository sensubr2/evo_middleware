/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/jsutil.h>

/*
    Integer pseudo random number generator with periods 2^128 - 1.

    The algorithm of following functions base on "Xorshift RNGs" by George Marsaglia, the Florida State University.
*/

#define jsutil_random_FNV1a32_OFFSET_BASIS 0x811c9dc5
#define jsutil_random_FNV1a32_PRIME 0x01000193
#define jsutil_random_FNV1a32_OP(hash, seed) (((hash) ^ ((seed) & 0xff)) * jsutil_random_FNV1a32_PRIME)

sii_bool
jsutil_random_initialize(jsutil_random_state *self, sii_int in_seed)
{
    sii_word seed, hash;
    sii_int i;

    self->fX = 123456789;
    self->fY = 362436069;
    self->fZ = 521288629;
    self->fW = 88675123;

    /* To avoid correlation to the seed value */
    seed = sii_reint_cast(sii_word, in_seed);
    hash = jsutil_random_FNV1a32_OFFSET_BASIS;
    for (i = 0; i < sii_sizeof(sii_word); i++) {
        hash = jsutil_random_FNV1a32_OP(hash, seed);
        seed >>= 8;
    }
    self->fW = hash;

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
