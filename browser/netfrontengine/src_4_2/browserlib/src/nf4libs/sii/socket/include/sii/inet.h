/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_INET_H
#define SII_INET_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

SII_BEGIN_C_LINKAGE

sii_bool sii_inet_ac_pton(sii_ip_addr_type in_type, sii_char *in_s, sii_int in_chars, sii_ip_addr *out_addr);
sii_bool sii_inet_uc_pton(sii_ip_addr_type in_type, sii_wchar *in_s, sii_int in_chars, sii_ip_addr *out_addr);

SII_END_C_LINKAGE

#endif
