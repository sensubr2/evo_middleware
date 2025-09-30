/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/clib.h>
#include <sii/unicode.h>
#include <sii/inet.h>


#define MAX_IPV6_PIECES 8

/* sii_char version */

/* Negative values unsupported. */
static sii_int
sii_inet_ac_strtoi10(sii_char *in_s, sii_int in_chars, sii_int *out_remain_chars, sii_bool *out_overflow)
{
    sii_int result, i, d;
    sii_bool overflow;

    result = 0;
    overflow = sii_false;
    for (i = 0; i < in_chars; i++) {
        if (!sii_ac_isdigit(in_s[i])) {
            break;
        }
        d = sii_ac_ctoi(in_s[i]);
        if ((SII_INT_MAX - d) / 10 < result) {
            result = SII_INT_MAX;
            overflow = sii_true;
            break;
        }
        result *= 10;
        result += d;
    }
    if (out_remain_chars) {
        *out_remain_chars = in_chars - i;
    }
    if (out_overflow) {
        *out_overflow = overflow;
    }
    return result;
}

/* Negative values unsupported. */
static sii_int
sii_inet_ac_strtoi16(sii_char *in_s, sii_int in_chars, sii_int *out_remain_chars, sii_bool *out_overflow)
{
    sii_int result, i, x;
    sii_bool overflow;

    result = 0;
    overflow = sii_false;
    for (i = 0; i < in_chars; i++) {
        if (!sii_ac_isxdigit(in_s[i])) {
            break;
        }
        x = sii_ac_ctoi(in_s[i]);
        if ((SII_INT_MAX - x) >> 4 < result) {
            result = SII_INT_MAX;
            overflow = sii_true;
            break;
        }
        result <<= 4;
        result += x;
    }
    if (out_remain_chars) {
        *out_remain_chars = in_chars - i;
    }
    if (out_overflow) {
        *out_overflow = overflow;
    }
    return result;
}

/* convert IPv4 address string to sii_ip_addr */
sii_bool
sii_inet_ac_read_netaddr_v4(sii_char *in_s, sii_int in_len, sii_ip_addr *out_addr)
{
    sii_ac_split_ss ss[2];
    sii_int i;
    sii_int val;
    sii_int remains;
    sii_ip_addr addr;

    sii_memset(&addr, 0, sizeof(sii_ip_addr));
    addr.fType = SII_IP_ADDR_TYPE_V4;

    SII_AC_SPLIT_SS_SET(ss[0], in_s, in_len);
    for (i = 0; i < 3; i++) {
        if (!sii_ac_splboth_char(ss, SII_C('.')) || ss[1].chars <= 0) {
            return sii_false;
        }
        val = sii_inet_ac_strtoi10(ss[1].s, ss[1].chars, &remains, sii_nil);
        if (remains > 0 || val < 0 || 0xFF < val) {
            return sii_false;
        }
        addr.fAddr[i] = (sii_byte)val;
    }
    if (ss[0].chars <= 0) {
        return sii_false;
    }
    val = sii_inet_ac_strtoi10(ss[0].s, ss[0].chars, &remains, sii_nil);
    if (remains > 0 || val < 0 || 0xFF < val) {
        return sii_false;
    }
    addr.fAddr[3] = (sii_byte)val;

    sii_memcpy(out_addr, &addr, sizeof(sii_ip_addr));
    return sii_true;
}

/* Convert IPv6 address string to sii_ip_addr.  See "RFC2373 -- IP
   Version 6 Addressing Architecture", "2.2 Text Representation of
   Addresses."
*/
static sii_bool
sii_inet_ac_read_netaddr_v6(sii_char *in_s, sii_int in_len, sii_ip_addr *out_addr)
{
    sii_ac_split_ss ss[2];
    sii_ip_addr addr, v4_addr;
    sii_int i, j, repeated_zeros;
    sii_int val;
    sii_int remains;
    sii_int shift, len;

    addr.fType = SII_IP_ADDR_TYPE_V6;

    repeated_zeros = -1;
    j = 0;

    SII_AC_SPLIT_SS_SET(ss[0], in_s, in_len);

    if (ss[0].chars < 2) {
        return sii_false;
    }

    if (ss[0].s[0] == SII_C(':') && ss[0].s[1] == SII_C(':')) {
        SII_AC_SS_FORWARD(ss[0].s, ss[0].chars, 2);
        repeated_zeros = j;
    }

    for (i = 0; i < MAX_IPV6_PIECES && ss[0].chars > 0; i++) {
        if (sii_ac_splboth_char(ss, SII_C(':'))) {
            /* We have already processed "::". So we must have a valid
               16-bit piece. */
            if (ss[1].chars <= 0) {
                return sii_false;
            }
            /* The ':' must be in between 16-bit pieces. */
            if (ss[0].chars <= 0) {
                return sii_false;
            }
            val = sii_inet_ac_strtoi16(ss[1].s, ss[1].chars, &remains, sii_nil);
            if (remains > 0 || val < 0 || SII_USHORT_MAX < val) {
                return sii_false;
            }
            addr.fAddr[j++] = (sii_byte)((val >> 8) & 0xff);
            addr.fAddr[j++] = (sii_byte)(val & 0xff);
            if (repeated_zeros < 0) {
                if (ss[0].chars > 0 && ss[0].s[0] == SII_C(':')) {
                    SII_AC_SS_INC(ss[0].s, ss[0].chars);
                    repeated_zeros = j;
                }
            }
        } else {
            /* The 7th and 8th 16-bit pieces can be expressed in
               dot-decimal notation, that is, in the standard IPv4
               representation. */
            if (j <= MAX_IPV6_PIECES * 2 - 4 && sii_inet_ac_read_netaddr_v4(ss[1].s, ss[1].chars, &v4_addr)) {
                sii_memcpy(&addr.fAddr[j], v4_addr.fAddr, sizeof(sii_byte) * 4);
                j += 4;
                break;
            }
            val = sii_inet_ac_strtoi16(ss[1].s, ss[1].chars, &remains, sii_nil);
            if (remains > 0 || val < 0 || SII_USHORT_MAX < val) {
                return sii_false;
            }
            addr.fAddr[j++] = (sii_byte)((val >> 8) & 0xff);
            addr.fAddr[j++] = (sii_byte)(val & 0xff);
            break;
        }
    }

    if (repeated_zeros < 0) {
        if (j != MAX_IPV6_PIECES * 2 || ss[0].chars > 0) {
            return sii_false;
        }
    } else {
        if (j > (MAX_IPV6_PIECES - 2) * 2) {
            return sii_false;
        }
        shift = MAX_IPV6_PIECES * 2 - j;
        len = j - repeated_zeros;
        sii_memmove(&addr.fAddr[repeated_zeros + shift], &addr.fAddr[repeated_zeros], len);
        for (i = 0; i < shift; i++) {
            addr.fAddr[repeated_zeros + i] = 0;
        }
    }

    sii_memcpy(out_addr, &addr, sizeof(sii_ip_addr));
    return sii_true;
}

sii_bool
sii_inet_ac_pton(sii_ip_addr_type in_type, sii_char *in_s, sii_int in_chars, sii_ip_addr *out_addr)
{
    switch (in_type) {
    case SII_IP_ADDR_TYPE_V4:
        return sii_inet_ac_read_netaddr_v4(in_s, in_chars, out_addr);
    case SII_IP_ADDR_TYPE_V6:
        return sii_inet_ac_read_netaddr_v6(in_s, in_chars, out_addr);
    default:
        return sii_false;
    }
}


/* sii_wchar version */

/* Negative values unsupported. */
static sii_int
sii_inet_uc_strtoi10(sii_wchar *in_s, sii_int in_chars, sii_int *out_remain_chars, sii_bool *out_overflow)
{
    sii_int result, i, d;
    sii_bool overflow;

    result = 0;
    overflow = sii_false;
    for (i = 0; i < in_chars; i++) {
        if (!sii_uc_isdigit(in_s[i])) {
            break;
        }
        d = sii_uc_ctoi(in_s[i]);
        if ((SII_INT_MAX - d) / 10 < result) {
            result = SII_INT_MAX;
            overflow = sii_true;
            break;
        }
        result *= 10;
        result += d;
    }
    if (out_remain_chars) {
        *out_remain_chars = in_chars - i;
    }
    if (out_overflow) {
        *out_overflow = overflow;
    }
    return result;
}

/* Negative values unsupported. */
static sii_int
sii_inet_uc_strtoi16(sii_wchar *in_s, sii_int in_chars, sii_int *out_remain_chars, sii_bool *out_overflow)
{
    sii_int result, i, x;
    sii_bool overflow;

    result = 0;
    overflow = sii_false;
    for (i = 0; i < in_chars; i++) {
        if (!sii_uc_isxdigit(in_s[i])) {
            break;
        }
        x = sii_uc_ctoi(in_s[i]);
        if ((SII_INT_MAX - x) >> 4 < result) {
            result = SII_INT_MAX;
            overflow = sii_true;
            break;
        }
        result <<= 4;
        result += x;
    }
    if (out_remain_chars) {
        *out_remain_chars = in_chars - i;
    }
    if (out_overflow) {
        *out_overflow = overflow;
    }
    return result;
}

/* convert IPv4 address string to sii_ip_addr */
sii_bool
sii_inet_uc_read_netaddr_v4(sii_wchar *in_s, sii_int in_len, sii_ip_addr *out_addr)
{
    sii_uc_split_ss ss[2];
    sii_int i;
    sii_int val;
    sii_int remains;
    sii_ip_addr addr;

    sii_memset(&addr, 0, sizeof(sii_ip_addr));
    addr.fType = SII_IP_ADDR_TYPE_V4;

    SII_UC_SPLIT_SS_SET(ss[0], in_s, in_len);
    for (i = 0; i < 3; i++) {
        if (!sii_uc_splboth_char(ss, SII_C('.')) || ss[1].chars <= 0) {
            return sii_false;
        }
        val = sii_inet_uc_strtoi10(ss[1].s, ss[1].chars, &remains, sii_nil);
        if (remains > 0 || val < 0 || 0xFF < val) {
            return sii_false;
        }
        addr.fAddr[i] = (sii_byte)val;
    }
    if (ss[0].chars <= 0) {
        return sii_false;
    }
    val = sii_inet_uc_strtoi10(ss[0].s, ss[0].chars, &remains, sii_nil);
    if (remains > 0 || val < 0 || 0xFF < val) {
        return sii_false;
    }
    addr.fAddr[3] = (sii_byte)val;

    sii_memcpy(out_addr, &addr, sizeof(sii_ip_addr));
    return sii_true;
}

/* Convert IPv6 address string to sii_ip_addr.  See "RFC2373 -- IP
   Version 6 Addressing Architecture", "2.2 Text Representation of
   Addresses."
*/
static sii_bool
sii_inet_uc_read_netaddr_v6(sii_wchar *in_s, sii_int in_len, sii_ip_addr *out_addr)
{
    sii_uc_split_ss ss[2];
    sii_ip_addr addr, v4_addr;
    sii_int i, j, repeated_zeros;
    sii_int val;
    sii_int remains;
    sii_int shift, len;

    addr.fType = SII_IP_ADDR_TYPE_V6;

    repeated_zeros = -1;
    j = 0;

    SII_UC_SPLIT_SS_SET(ss[0], in_s, in_len);

    if (ss[0].chars < 2) {
        return sii_false;
    }

    if (ss[0].s[0] == SII_C(':') && ss[0].s[1] == SII_C(':')) {
        SII_UC_SS_FORWARD(ss[0].s, ss[0].chars, 2);
        repeated_zeros = j;
    }

    for (i = 0; i < MAX_IPV6_PIECES && ss[0].chars > 0; i++) {
        if (sii_uc_splboth_char(ss, SII_C(':'))) {
            /* We have already processed "::". So we must have a valid
               16-bit piece. */
            if (ss[1].chars <= 0) {
                return sii_false;
            }
            /* The ':' must be in between 16-bit pieces. */
            if (ss[0].chars <= 0) {
                return sii_false;
            }
            val = sii_inet_uc_strtoi16(ss[1].s, ss[1].chars, &remains, sii_nil);
            if (remains > 0 || val < 0 || SII_USHORT_MAX < val) {
                return sii_false;
            }
            addr.fAddr[j++] = (sii_byte)((val >> 8) & 0xff);
            addr.fAddr[j++] = (sii_byte)(val & 0xff);
            if (repeated_zeros < 0) {
                if (ss[0].chars > 0 && ss[0].s[0] == SII_C(':')) {
                    SII_UC_SS_INC(ss[0].s, ss[0].chars);
                    repeated_zeros = j;
                }
            }
        } else {
            /* The 7th and 8th 16-bit pieces can be expressed in
               dot-decimal notation, that is, in the standard IPv4
               representation. */
            if (j <= MAX_IPV6_PIECES * 2 - 4 && sii_inet_uc_read_netaddr_v4(ss[1].s, ss[1].chars, &v4_addr)) {
                sii_memcpy(&addr.fAddr[j], v4_addr.fAddr, sizeof(sii_byte) * 4);
                j += 4;
                break;
            }
            val = sii_inet_uc_strtoi16(ss[1].s, ss[1].chars, &remains, sii_nil);
            if (remains > 0 || val < 0 || SII_USHORT_MAX < val) {
                return sii_false;
            }
            addr.fAddr[j++] = (sii_byte)((val >> 8) & 0xff);
            addr.fAddr[j++] = (sii_byte)(val & 0xff);
            break;
        }
    }

    if (repeated_zeros < 0) {
        if (j != MAX_IPV6_PIECES * 2 || ss[0].chars > 0) {
            return sii_false;
        }
    } else {
        if (j > (MAX_IPV6_PIECES - 2) * 2) {
            return sii_false;
        }
        shift = MAX_IPV6_PIECES * 2 - j;
        len = j - repeated_zeros;
        sii_memmove(&addr.fAddr[repeated_zeros + shift], &addr.fAddr[repeated_zeros], len);
        for (i = 0; i < shift; i++) {
            addr.fAddr[repeated_zeros + i] = 0;
        }
    }

    sii_memcpy(out_addr, &addr, sizeof(sii_ip_addr));
    return sii_true;
}

sii_bool
sii_inet_uc_pton(sii_ip_addr_type in_type, sii_wchar *in_s, sii_int in_chars, sii_ip_addr *out_addr)
{
    switch (in_type) {
    case SII_IP_ADDR_TYPE_V4:
        return sii_inet_uc_read_netaddr_v4(in_s, in_chars, out_addr);
    case SII_IP_ADDR_TYPE_V6:
        return sii_inet_uc_read_netaddr_v6(in_s, in_chars, out_addr);
    default:
        return sii_false;
    }
}
