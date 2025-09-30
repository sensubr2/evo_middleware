/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_PEER_DEBUG_H
#define SII_PEER_DEBUG_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

SII_BEGIN_C_LINKAGE

void sii_peer_debug_printf(char *in_format, ...);
void sii_peer_debug_printf_w(char *in_format, ...);
void sii_peer_debug_assert_fail(char *in_condition, char *in_filename, int in_lineno, int in_verbosity, char *in_msg);

sii_int sii_peer_debug_backtrace(sii_int in_buffer_size, void **out_buffer);
sii_int sii_peer_debug_address_to_symbol(void *in_address, sii_int in_buffer_size, sii_char *out_buffer);

SII_END_C_LINKAGE

#endif /* SII_PEER_DEBUG_H */
