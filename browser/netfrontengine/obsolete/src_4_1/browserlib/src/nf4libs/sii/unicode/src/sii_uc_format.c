/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unicode.h>
#include <sii/clib.h>

SII_ROM  sii_byte cSiiUcCtoITable[128] = {
  0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,
  0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,
  0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,
     0,   1,   2,   3,   4,   5,   6,   7,   8,   9,0xff,0xff,0xff,0xff,0xff,0xff,
  0xff,  10,  11,  12,  13,  14,  15,  16,  17,  18,  19,  20,  21,  22,  23,  24,
    25,  26,  27,  28,  29,  30,  31,  32,  33,  34,  35,0xff,0xff,0xff,0xff,0xff,
  0xff,  10,  11,  12,  13,  14,  15,  16,  17,  18,  19,  20,  21,  22,  23,  24,
    25,  26,  27,  28,  29,  30,  31,  32,  33,  34,  35,0xff,0xff,0xff,0xff,0xff
};
SII_ROM sii_char cSiiUcItoCLowerTable[36] = {
    '0','1','2','3','4','5','6','7','8','9',
    'a','b','c','d','e','f','g','h','i','j',
    'k','l','m','n','o','p','q','r','s','t',
    'u','v','w','x','y','z'
};
SII_ROM sii_char cSiiUcItoCUpperTable[36] = {
    '0','1','2','3','4','5','6','7','8','9',
    'A','B','C','D','E','F','G','H','I','J',
    'K','L','M','N','O','P','Q','R','S','T',
    'U','V','W','X','Y','Z'
};

#ifdef SII_CONFIG_DEBUG
sii_int
sii_uc_ctoi(sii_int in_c)
{
    SII_ASSERT(0 <= in_c && in_c < 128);
    return cSiiUcCtoITable[in_c];
}

sii_int
sii_uc_itoc_lower(sii_int in_n)
{
    SII_ASSERT(0 <= in_n && in_n < 36);
    return cSiiUcItoCLowerTable[in_n];
}

sii_int
sii_uc_itoc_upper(sii_int in_n)
{
    SII_ASSERT(0 <= in_n && in_n < 36);
    return cSiiUcItoCUpperTable[in_n];
}
#endif

sii_int
sii_uc_format_int(sii_wchar *out_s, sii_int in_n, sii_int in_radix, sii_bool in_upper)
{
    sii_wchar buf[1 + 32]; /* The longest is "-10000000000000000000000000000000" as base2. */
    SII_ROM sii_char *itoc;
    sii_wchar *p, *ep;
    sii_word n, radix;
    sii_int i;

    SII_ASSERT(2 <= in_radix && in_radix <= 36);
    SII_ASSERT(SII_INT_MIN <= in_n && in_n <= SII_INT_MAX);

    itoc = in_upper ? cSiiUcItoCUpperTable : cSiiUcItoCLowerTable;
    p = ep = buf + SII_ARRAYSIZE(buf);
    n = (sii_word)(in_n < 0 ? -in_n : in_n);
    radix = sii_numeric_cast(sii_word, in_radix); /* just to avoid compiler warning */

    do {
        *--p = itoc[n % radix];
    } while ((n /= radix) != 0);
    if (in_n < 0) {
        *--p = '-';
    }
    i = ep - p;
    if (out_s) {
        sii_memcpy(out_s, p, i * sii_sizeof(sii_wchar));
    }
    return i;
}

sii_int
sii_uc_format_word(sii_wchar *out_s, sii_word in_n, sii_int in_radix, sii_bool in_upper)
{
    sii_wchar buf[32]; /* The longest is "11111111111111111111111111111111" as base2. */
    SII_ROM sii_char *itoc;
    sii_wchar *p, *ep;
    sii_int i;
    sii_word radix;

    SII_ASSERT(2 <= in_radix && in_radix <= 36);
    SII_ASSERT(in_n <= SII_WORD_MAX);

    itoc = in_upper ? cSiiUcItoCUpperTable : cSiiUcItoCLowerTable;
    p = ep = buf + SII_ARRAYSIZE(buf);
    radix = sii_numeric_cast(sii_word, in_radix); /* just to avoid compiler warning */

    do {
        *--p = itoc[in_n % radix];
    } while ((in_n /= radix) != 0);
    i = ep - p;
    if (out_s) {
        sii_memcpy(out_s, p, i * sii_sizeof(sii_wchar));
    }
    return i;
}
